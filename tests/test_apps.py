#!/usr/bin/env python3
"""Read-only candidate inventory fixtures, not PS4 registry tests."""
from pathlib import Path
import hashlib,json,os,subprocess,tempfile,shutil
ROOT=Path(__file__).resolve().parent.parent
BINARY=Path(os.environ.get('PS4DM_APPS_BINARY',ROOT/'build/host/test_apps'))
PKG=ROOT/'dist/release-b50/Caramelo-PKG-0.1.49-b50-test.pkg'
def run(roots,mode=None):
    env={**os.environ};env.pop("APPS_QUERY_MODE",None)
    if mode:env["APPS_QUERY_MODE"]=mode
    return json.loads(subprocess.check_output([str(BINARY),*[str(p) for p in roots]],cwd=ROOT,env=env).decode().splitlines()[-1])
def main():
    with tempfile.TemporaryDirectory(prefix='caramelo-apps-') as tmp:
        base=Path(tmp);roots=[base/'internal',base/'ext0',base/'absent'];roots[0].mkdir();roots[1].mkdir()
        def put(root,title,kind):
            folder=root/title;folder.mkdir()
            if kind=='valid':shutil.copyfile(PKG,folder/'app.pkg')
            elif kind=='broken':(folder/'app.pkg').write_bytes(b'not a package')
            elif kind=='link':(folder/'app.pkg').symlink_to(PKG)
            elif kind=='fifo':os.mkfifo(folder/'app.pkg')
        digest=hashlib.sha256(PKG.read_bytes()).hexdigest()
        put(roots[0],'PSDM00004','valid');put(roots[1],'PSDM00004','valid');put(roots[0],'CRML00001','broken');put(roots[0],'CRML00003','link');put(roots[0],'CRML00004','fifo')
        (roots[0]/'CRML00002').symlink_to(roots[1]/'PSDM00004',target_is_directory=True);(roots[0]/'invalid-id').mkdir()
        r=run(roots);assert r['captured'] and not r['system_registration_checked'] and r['scope']=='initial_package_inventory'
        assert r['candidate_count']==5 and not r['roots'][2]['opened'];assert 'CRML00002' not in [x['title_id'] for x in r['items']]
        good=[x for x in r['items'] if x['title_id']=='PSDM00004'];assert len(good)==2 and all(x['metadata_valid'] and x['duplicate_title_id'] and x['package']['title_id']=='PSDM00004' for x in good)
        assert all(not x['metadata_valid'] and x['package'] is None for x in r['items'] if x['title_id']!='PSDM00004')
        assert hashlib.sha256(PKG.read_bytes()).hexdigest()==digest and (roots[0]/'CRML00003/app.pkg').is_symlink()
        assert not any(str(p) in json.dumps(r) for p in roots)
        for mode in ['all_present','partial','refused','term']:
            q=run(roots,mode);v=q['registration_query'];assert v['total']==5 and v['unique_titles']==4 and not v['busy']
            assert q['roots']==r['roots'] and [(x['title_id'],x['slot'],x['package']) for x in q['items']]==[(x['title_id'],x['slot'],x['package']) for x in r['items']]
            if mode=='all_present':assert v['state']=='done' and v['recognized']==5 and v['checked']==5 and q['system_registration_checked']
            elif mode=='refused':assert v['state']=='failed' and v['checked']==0 and v['errors']==5 and all(x['registration']=='query_error' for x in q['items'])
            elif mode=='partial':assert v['state']=='partial' and v['recognized']==3 and v['absent']==1 and v['errors']==1 and not q['system_registration_checked']
            else:assert v['state']=='partial' and v['termination_error']=='0xffffffdf' and not q['system_registration_checked']
        for i in range(140):(roots[1]/f'TEST{i:05d}').mkdir()
        r=run(roots);assert r['candidate_count']==128 and r['roots'][1]['limited'] and all(x['registration']=='not_checked' for x in r['items'])
        print(json.dumps({'passed':True,'valid_metadata':True,'duplicates':True,'missing_root':True,'symlink_directory_skipped':True,'symlink_file_and_FIFO_refused':True,'candidate_limit':128,'source_PKG_hash_preserved':True,'explicit_registry_mock_deduplicated_busy_guard_states':True,'no_PS4_registry_or_file_writes':True}))
if __name__=='__main__':main()
