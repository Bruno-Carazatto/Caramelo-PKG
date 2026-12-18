#!/usr/bin/env python3
"""Real read-only report endpoint: schema, omission and catalog/queue/file preservation."""
import hashlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
import re
from pathlib import Path
import subprocess
import tempfile
import threading
import time
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen
ROOT=Path(__file__).resolve().parent.parent
BASE='http://127.0.0.1:8130'
BUILD=int(re.search(r'PSDM_BUILD (\d+)',(ROOT/'src/version.h').read_text()).group(1))
DATA=bytes(range(256))*32
class Source(BaseHTTPRequestHandler):
    def do_HEAD(self): self.send_response(200);self.send_header('Content-Length',str(len(DATA)));self.end_headers()
    def do_GET(self): self.do_HEAD();self.wfile.write(DATA)
    def log_message(self,*_): pass

def api(path,body=None):
    req=Request(BASE+path,data=None if body is None else json.dumps(body).encode(),headers={'Content-Type':'application/json'})
    with urlopen(req,timeout=5) as f:return json.load(f)
def wait(fn):
    until=time.monotonic()+12
    while time.monotonic()<until:
        try:
            value=fn()
            if value:return value
        except (URLError,ConnectionError):pass
        time.sleep(.05)
    raise AssertionError('Local report test timed out')
def main():
    server=ThreadingHTTPServer(('127.0.0.1',0),Source);threading.Thread(target=server.serve_forever,daemon=True).start()
    try:
        with tempfile.TemporaryDirectory(prefix='caramelo-report-') as tmp:
            root=Path(tmp);state=root/'state';state.mkdir();catalog={'items':[{'url':'https://192.0.2.9/SECRET-FILE.pkg?token=SECRET-TOKEN','name':'SECRET-NAME'}]};(state/'catalog.json').write_text(json.dumps(catalog))
            marker=root/'SECRET-INSTALLED';marker.write_bytes(b'installed marker untouched');marker_hash=hashlib.sha256(marker.read_bytes()).hexdigest()
            with (root/'server.log').open('wb') as log:
                binary=Path(os.environ.get('PS4DM_TEST_BINARY',ROOT/'build/host/ps4dm'))
                proc=subprocess.Popen([str(binary)],cwd=ROOT,env={**os.environ,'PS4DM_HOME':tmp},stdout=log,stderr=log)
                try:
                    wait(lambda:api('/api/state'))
                    url=f'http://127.0.0.1:{server.server_port}/SECRET-DOWNLOAD.pkg?token=SECRET-TOKEN'
                    api('/api/downloads',{'url':url,'dir':str(root/'downloads'),'connections':1})
                    wait(lambda:any(x['state']=='done' for x in api('/api/state')['downloads']))
                    inventory=api('/api/apps');assert inventory['scope']=='initial_package_inventory' and inventory['captured'] and not inventory['system_registration_checked'] and len(inventory['roots'])==3
                    assert inventory['registration_query']['state']=='idle'
                    # Fixed host roots have no candidates: supplied title IDs must not create a query.
                    try:api('/api/apps/check',{'title_id':'PSDM00004'})
                    except HTTPError as e:assert e.code in (400,409)
                    else:raise AssertionError('No-candidate query unexpectedly accepted')
                    browser=api('/api/files/browser');assert browser['read_only'] and not browser['live'] and browser['scope']=='startup_download_directories' and len(browser['roots'])==3
                    assert browser['roots'][0]['captured'] and browser['roots'][0]['available']
                    assert not any(x['name']=='SECRET-DOWNLOAD.pkg' for x in browser['roots'][0]['entries']) # downloaded after initial capture
                    assert api('/api/files/browser?path=/outside&slot=99')==browser
                    try:api('/api/files/browser',{'path':'/outside','refresh':True})
                    except HTTPError as e:assert e.code in (403,404)
                    else:raise AssertionError('Browser must not accept POST/refresh')
                    before=api('/api/state')['downloads'];catalog_before=(state/'catalog.json').read_bytes();queue_before=(state/'queue.json').read_bytes() if (state/'queue.json').exists() else None
                    output=root/'downloads'/'SECRET-DOWNLOAD.pkg';assert output.read_bytes()==DATA
                    for _ in range(3):
                        with urlopen(BASE+'/api/report',timeout=5) as f:
                            raw=f.read();assert 'application/json' in f.headers['Content-Type'];assert 'attachment;' in f.headers['Content-Disposition'] and f'b{BUILD}.json' in f.headers['Content-Disposition'];assert 'no-store' in f.headers['Cache-Control']
                        report=json.loads(raw);text=raw.decode()
                        assert report['schema']==1 and report['build']==BUILD and report['sources']==1
                        assert report['queue']['available'] and report['queue']['total']==report['queue']['done']==1
                        assert report['privacy']=={'mode':'allowlist_v1','raw_logs_included':False,'automatic_upload':False}
                        assert len(report['storage'])==3 and report['storage'][0]['free_bytes']>0
                        assert not any(secret in text for secret in ['SECRET',tmp,'127.0.0.1','192.0.2.9',url,'stored_path','cookie'])
                        assert set(report)=={'schema','version','build','platform','sources','queue','native_ui','installer','storage','privacy','limits'}
                    try:api('/api/report',{})
                    except HTTPError as e:assert e.code in (403,404)
                    else:raise AssertionError('Report endpoint must not accept POST')
                    assert api('/api/state')['downloads']==before and api('/api/catalog')==catalog and api('/api/apps')==inventory and api('/api/files/browser')==browser
                    assert (state/'catalog.json').read_bytes()==catalog_before
                    if queue_before is not None:assert (state/'queue.json').read_bytes()==queue_before
                    assert output.read_bytes()==DATA and hashlib.sha256(marker.read_bytes()).hexdigest()==marker_hash
                    with urlopen(BASE) as f:assert b'Baixar relat' in f.read()
                    print(json.dumps({'passed':True,'reports':3,'queue_preserved':True,'catalog_preserved':True,'file_and_marker_hash_preserved':True,'secret_omission':True,'download_headers':True,'POST_refused':True}))
                finally:
                    proc.terminate();proc.wait(timeout=10)
    finally:server.shutdown();server.server_close()
if __name__=='__main__':main()
