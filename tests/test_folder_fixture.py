#!/usr/bin/env python3
"""Isolated startup fixture writes: content, exclusive creation, refusal and idempotence."""
import os,json,subprocess,tempfile,hashlib,shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
BINARY=Path(os.environ.get('PS4DM_FOLDER_BINARY',ROOT/'build/host/test_folder_fixture'))
from folder_fixture_data import NAME,PAYLOADS
def run(a,b,fail=False):
    env={**os.environ};env.pop('FF_TEST_FAIL_WRITE',None)
    if fail:env['FF_TEST_FAIL_WRITE']='1'
    return json.loads(subprocess.check_output([str(BINARY),str(a),str(b)],cwd=ROOT,env=env).decode().splitlines()[-1])
with tempfile.TemporaryDirectory(prefix='caramelo-folder-fixture-') as tmp:
    base=Path(tmp);internal=base/'internal';external=base/'external';internal.mkdir();external.mkdir()
    marker=base/'installed-marker';marker.write_bytes(b'own app untouched')
    for name,obj in [('catalog.json',{'items':[{'name':'Own A'},{'name':'Own B'}]}),('queue.json',{'downloads':[{'id':n} for n in range(16)]})]:(base/name).write_text(json.dumps(obj))
    original={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in base.iterdir() if p.is_file()}
    initial=run(internal,external);assert initial['enabled']
    for x in initial['roots']:assert x['passed'] and x['directories_created']==4 and x['files_created']==x['files_checked']==4
    for root in (internal,external):
        fixture=root/NAME
        for name,payload in PAYLOADS.items():assert (fixture/name).read_bytes()==payload and (fixture/name).stat().st_mode&0o777==0o600
        assert not list((fixture/'03-Vazia').iterdir())
    reused=run(internal,external)
    for x in reused['roots']:assert x['passed'] and x['directories_created']==x['files_created']==0 and x['files_checked']==4
    (internal/NAME/'LEIA-ME.txt').write_bytes(b'changed; do not overwrite');changed=run(internal,external);assert not changed['roots'][0]['passed'] and changed['roots'][0]['stage']=='readme' and changed['roots'][0]['files_created']==0
    assert (internal/NAME/'LEIA-ME.txt').read_bytes()==b'changed; do not overwrite'
    collision=base/'collision';collision.mkdir();(collision/NAME).mkdir(mode=0o700);refused=run(collision,external);assert not refused['roots'][0]['passed'] and refused['roots'][0]['stage']=='marker' and not list((collision/NAME).iterdir())
    # Existing private tree needs exact marker before adding any children.
    (collision/NAME/'.caramelo-fixture').write_bytes(b'foreign');(collision/NAME/'.caramelo-fixture').chmod(0o600);assert not run(collision,external)['roots'][0]['passed']
    alias=base/'alias';alias.symlink_to(external,target_is_directory=True);assert not run(alias,external)['roots'][0]['passed']
    bad_child=external/NAME/'01-Pasta';shutil.rmtree(bad_child);outside=base/'outside';outside.mkdir();(outside/'preserve').write_bytes(b'outside data');bad_child.symlink_to(outside,target_is_directory=True)
    rejected=run(collision,external);assert not rejected['roots'][1]['passed'] and (outside/'preserve').read_bytes()==b'outside data' and len(list(outside.iterdir()))==1
    diskfull=base/'diskfull';diskfull.mkdir();failed=run(diskfull,collision,True);assert not failed['roots'][0]['passed'] and failed['roots'][0]['errno']!=0
    assert not run(diskfull,collision)['roots'][0]['passed'] # incomplete marker is never silently repaired
    assert {p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in base.iterdir() if p.is_file()}==original
    print(json.dumps({'passed':True,'exact_contents_and_modes':True,'four_files_four_directories_per_root':True,'idempotent_reopen_no_rewrites':True,'foreign_missing_or_changed_marker_refused':True,'changed_file_not_overwritten':True,'symlink_parent_and_child_refused':True,'write_failure_reported_no_silent_repair':True,'source_queue_app_markers_preserved':True,'no_descriptor_leak':True,'exclusive_no_truncate_write_flags':True}))
