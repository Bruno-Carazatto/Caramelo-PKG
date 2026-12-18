#!/usr/bin/env python3
"""Real host boot: bind startup file snapshot to two sources/sixteen inert fixture tasks."""
from pathlib import Path
import hashlib,json,os,subprocess,tempfile,time
from urllib.request import Request,urlopen
from urllib.error import HTTPError,URLError
from folder_fixture_data import NAME,PAYLOADS
ROOT=Path(__file__).resolve().parent.parent
BINARY=Path(os.environ.get("PS4DM_TEST_BINARY",ROOT/"build/host/ps4dm"))
EXPECT_FIXTURE=os.environ.get("PS4DM_EXPECT_FOLDER_FIXTURE")=="1"
BASE='http://127.0.0.1:8130'
def get(path):
    with urlopen(BASE+path,timeout=10) as f:return json.load(f)
def launch(root):
    log=(root/'server.log').open('ab');proc=subprocess.Popen([str(BINARY)],cwd=ROOT,env={**os.environ,'PS4DM_HOME':str(root)},stdout=log,stderr=log)
    for _ in range(100):
        try:get('/api/state');return proc,log
        except (OSError,URLError):
            if proc.poll() is not None:raise AssertionError('server exited')
            time.sleep(.05)
    proc.terminate();proc.wait(timeout=10);log.close();raise AssertionError('server not ready')
with tempfile.TemporaryDirectory(prefix='caramelo-browser-api-') as tmp:
    root=Path(tmp);state=root/'state';state.mkdir();downloads=root/'downloads';downloads.mkdir()
    sources={'items':[{'name':'Own A','url':'https://example.com/a.pkg'},{'name':'Own B','url':'https://example.com/b.pkg'}]}
    (state/'catalog.json').write_text(json.dumps(sources));tasks=[]
    for i in range(16):
        name='caramelo-queue-proprio.bin' if i==0 else f'own-{i}.bin';(downloads/name).write_bytes(bytes([i])*64)
        tasks.append({'id':i+1,'name':name,'url':f'https://example.com/own-{i}.bin','dir':str(downloads),'state':'done' if i<14 else 'failed','size':64,'done':64 if i<14 else 0,'error':'' if i<14 else 'fixture failure','conns':1})
    (state/'queue.json').write_text(json.dumps({'next_id':17,'downloads':tasks}))
    (downloads/'caramelo-download-runtime-aux.bin').write_bytes(b'auxiliary stays');(downloads/'nota.txt').write_bytes(b'other stays')
    (root/'installed-marker').write_bytes(b'app untouched')
    def seals():return {str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in [p for p in downloads.rglob('*') if p.is_file()]+[root/'installed-marker',state/'catalog.json']}
    original=seals();expected=dict(original)
    if EXPECT_FIXTURE:
        expected.update({f"downloads/{NAME}/{name}":hashlib.sha256(payload).hexdigest() for name,payload in PAYLOADS.items()})
    baseline=None
    for cycle in range(2):
        proc,log=launch(root)
        try:
            before=get('/api/state')['downloads'];catalog=get('/api/catalog');browser=get('/api/files/browser');queue=(state/'queue.json').read_bytes()
            assert len(before)==16 and sum(x['state']=='done' for x in before)==14 and sum(x['state']=='failed' for x in before)==2
            assert catalog==sources and browser['queue_links_captured'] and browser['read_only'] and not browser['live']
            entries=browser['roots'][0]['entries'];assert sum(x['group']==1 for x in entries)==16
            fixture=get('/api/files/fixture');assert fixture['enabled']==EXPECT_FIXTURE
            if EXPECT_FIXTURE:
                status=fixture['roots'][0];assert status['passed'] and status['files_checked']==4 and status['files_created']==(0 if cycle else 4)
                assert status['directories_created']==(0 if cycle else 4)
                by_id={x['id']:x for x in entries}
                def relative(e):
                    parts=[]
                    while e['id']!=0:parts.append(e['name']);e=by_id[e['parent']]
                    return '/'.join(reversed(parts))
                paths={relative(e):e for e in entries}
                for name,payload in PAYLOADS.items():assert paths[f'{NAME}/{name}']['size']==len(payload)
                assert paths[f'{NAME}/01-Pasta/02-Subpasta']['scanned'] and paths[f'{NAME}/03-Vazia']['scanned']
            try:urlopen(Request(BASE+'/api/files/fixture',data=b'{}',headers={'Content-Type':'application/json'}),timeout=5)
            except HTTPError as e:assert e.code in (403,404)
            else:raise AssertionError('Fixture must never accept a runtime POST')
            assert get('/api/files/fixture')==fixture

            assert {x['queue_id'] for x in entries if x['group']==1}==set(range(1,17))
            assert next(x for x in entries if x['name']=='caramelo-queue-proprio.bin')['group']==1
            assert next(x for x in entries if x['name']=='caramelo-download-runtime-aux.bin')['group']==2
            assert next(x for x in entries if x['name']=='nota.txt')['group']==3
            assert get('/api/files/browser?path=/outside&refresh=true')==browser
            try:urlopen(Request(BASE+'/api/files/browser',data=b'{"refresh":true}',headers={'Content-Type':'application/json'}),timeout=5)
            except HTTPError as e:assert e.code in (403,404)
            else:raise AssertionError('POST refresh unexpectedly accepted')
            report=get('/api/report');assert report['sources']==2 and report['queue']['total']==16
            assert not any(s in json.dumps(report) for s in ('own-','proprio.bin','installed-marker',str(root),'stored_path','queue_links_captured'))
            assert get('/api/state')['downloads']==before and get('/api/catalog')==catalog and get('/api/files/browser')==browser
            assert (state/'queue.json').read_bytes()==queue and seals()==expected
            # Node order may differ across filesystems; compare metadata keyed by captured relative name.
            metadata={x['name']:{k:v for k,v in x.items() if k not in ('id','parent')} for x in entries}
            if baseline:assert baseline==(before,catalog,metadata)
            baseline=(before,catalog,metadata)
        finally:proc.terminate();proc.wait(timeout=10);log.close()
    assert seals()==expected
    print(json.dumps({'passed':True,'two_sources_sixteen_tasks_preserved':True,'fourteen_done_two_failed':True,'queue_link_capture':True,'associated_over_auxiliary_prefix':True,'no_POST_refresh_or_arbitrary_path':True,'file_and_installed_marker_hashes_preserved':True,'private_report':True,'host_reopen_preserved':True,'no_real_download_or_install':True,'fixture_enabled':EXPECT_FIXTURE,'fixture_creation_or_disabled_state':True}))
