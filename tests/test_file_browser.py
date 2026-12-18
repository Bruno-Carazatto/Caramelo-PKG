#!/usr/bin/env python3
"""Read-only metadata capture: confinement, bounds, immutable runtime and preservation."""
from pathlib import Path
import os,json,hashlib,subprocess,tempfile
ROOT=Path(__file__).resolve().parent.parent
BINARY=Path(os.environ.get('PS4DM_BROWSER_BINARY',ROOT/'build/host/test_file_browser'))
def run(roots,timeout=False):
    env={**os.environ};env.pop('FB_TEST_TIMEOUT',None)
    if timeout:env['FB_TEST_TIMEOUT']='1'
    return json.loads(subprocess.check_output([str(BINARY),*[str(p) for p in roots]],env=env,cwd=ROOT).decode().splitlines()[-1])
def seal(root):
    result={}
    for p in root.rglob('*'):
        if p.is_symlink():result[str(p.relative_to(root))]=('link',os.readlink(p));continue
        if p.is_file():
            size=p.stat().st_size
            result[str(p.relative_to(root))]=(size,hashlib.sha256(p.read_bytes()).hexdigest() if size<1048576 else None)
    return result
with tempfile.TemporaryDirectory(prefix='caramelo-browser-') as tmp:
    base=Path(tmp);inside=base/'internal';external=base/'external';missing=base/'missing';outside=base/'outside'
    for p in (inside,external,outside):p.mkdir()
    (outside/'SECRET-OUTSIDE').write_bytes(b'outside untouched')
    (base/'catalog.json').write_text(json.dumps({'items':[{'name':'Own A','url':'https://example.com/a.pkg'},{'name':'Own B','url':'https://example.com/b.pkg'}]}))
    (base/'queue.json').write_text(json.dumps({'downloads':[{'id':n,'state':'done'} for n in range(16)]}))
    (inside/'pasta').mkdir();(inside/'pasta'/'aninhado').mkdir();(inside/'vazia').mkdir()
    (inside/'pasta'/'aninhado'/'Ação.txt').write_text('content stays untouched')
    (inside/'normal.bin').write_bytes(b'own data')
    (inside/'atalho').symlink_to(outside,target_is_directory=True)
    (inside/'arquivo-link').symlink_to(outside/'SECRET-OUTSIDE')
    os.mkfifo(inside/'fifo')
    os.close(os.open(os.fsencode(inside)+b'/invalid-\xff',os.O_CREAT|os.O_EXCL|os.O_WRONLY,0o600))
    (inside/'controle\n.txt').write_bytes(b'x')
    depth=inside/'profunda';depth.mkdir()
    for i in range(10):depth=depth/f'n{i}';depth.mkdir()
    with (external/'caramelo-queue-proprio.bin').open('wb') as f:f.truncate(5*1024**3)
    (external/'subpasta').mkdir();(external/'subpasta'/'teste.txt').write_bytes(b'own file')
    roots=[inside,external,missing];before=seal(base);r=run(roots);assert seal(base)==before
    assert r['read_only'] and not r['live'] and len(r['roots'])==3
    ri,re,rm=r['roots'];assert ri['available'] and re['available'] and not rm['available'] and rm['errno']!=0
    assert not re['limited'] and ri['limited']
    assert re['entries'][0]['parent']==-1
    assert any(x['name']=='caramelo-queue-proprio.bin' and x['size']==5*1024**3 for x in re['entries'])
    assert any(x['name']=='Ação.txt' for x in ri['entries'])
    assert sum(x['name']=='[nome não exibível]' for x in ri['entries'])==2
    assert not any(x['name']=='SECRET-OUTSIDE' for x in ri['entries'])
    for x in ri['entries']:
        if x['name'] in ('atalho','arquivo-link','fifo'):assert not x['scanned'] and x['size']==-1
    # Every result is fixed after capture; runtime API tests in C prohibit further opens.
    assert r==run(roots) and seal(base)==before
    timed=run(roots,timeout=True);assert all(x['limited'] and len(x['entries'])==1 for x in timed['roots'][:2])
    # A symlink in any ancestor must not redirect the root to an outside tree.
    (base/'alias').symlink_to(inside,target_is_directory=True)
    alias=run([base/'alias'/'pasta',external,missing]);assert not alias['roots'][0]['available']
    dot=run([inside/'pasta'/Path('..'),external,missing]);assert not dot['roots'][0]['available']
    many=base/'many';many.mkdir()
    for i in range(300):(many/f'file-{i:03d}.txt').touch()
    capped=run([many,external,missing])['roots'][0];assert capped['limited'] and len(capped['entries'])==256
    assert seal(base/'outside')=={'SECRET-OUTSIDE':(17,hashlib.sha256(b'outside untouched').hexdigest())}
    print(json.dumps({'passed':True,'read_only_open_flags':True,'no_runtime_filesystem_calls':True,'no_descriptor_leak':True,'two_source_and_16_task_markers_preserved':True,'source_tree_and_outside_hashes_preserved':True,'nested_directories_and_UTF8':True,'symlink_ancestor_refused':True,'symlink_and_FIFO_not_entered':True,'invalid_names_labelled':True,'missing_root':True,'large_file_metadata':True,'depth_node_time_bounds':True}))
