#!/usr/bin/env python3
"""End-to-end host web API: verify -> HTTP download -> streamed integrity copy."""
import hashlib
import http.server
import json
from pathlib import Path
import socket
import subprocess
import tempfile
import threading
import time
import urllib.request
import urllib.error
ROOT=Path(__file__).resolve().parent.parent
DATA=(bytes(range(251))*((8*1024*1024//251)+1))[:8*1024*1024]
class Source(http.server.BaseHTTPRequestHandler):
    def log_message(self,*args): pass
    def do_GET(self):
        self.send_response(200);self.send_header('Content-Length',str(len(DATA)))
        self.send_header('Content-Type','application/octet-stream');self.end_headers();self.wfile.write(DATA)
source=http.server.ThreadingHTTPServer(('127.0.0.1',0),Source)
thread=threading.Thread(target=source.serve_forever,daemon=True);thread.start()
def request(base,path,body=None,code=200,binary=False):
    data=None if body is None else json.dumps(body).encode()
    req=urllib.request.Request(base+path,data=data,headers={'Content-Type':'application/json','Origin':base})
    try: response=urllib.request.urlopen(req,timeout=15)
    except urllib.error.HTTPError as e: response=e
    assert response.status==code,(path,response.status)
    payload=response.read()
    return payload if binary else json.loads(payload)
try:
    with tempfile.TemporaryDirectory(prefix='caramelo-runtime-api-') as temp:
        temp=Path(temp);internal=temp/'internal';external=temp/'external';internal.mkdir();external.mkdir()
        with socket.socket() as sock: sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
        base=f'http://127.0.0.1:{port}'
        proc=subprocess.Popen([str(ROOT/'build/host/test_drive_runtime_server'),str(port),str(internal),str(external)],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
        try:
            for _ in range(100):
                try: state=request(base,'/api/storage');break
                except (ConnectionError,urllib.error.URLError):time.sleep(.05)
            else:raise AssertionError('host API did not start')
            assert len(request(base,'/api/fs/roots')['roots'])==1
            assert state['external_downloads_enabled'] is False
            assert len(request(base,'/api/download-destinations')['roots'])==1
            assert state['drives'][1]['runtime']['ready']
            request(base,'/api/storage/download-test/data?id=ext0',code=409)
            url=f'http://127.0.0.1:{source.server_port}/payload.bin'
            request(base,'/api/storage/download-test',{'id':'ext0','url':url},code=409)
            moved=temp/'external-pinned';external.rename(moved);external.mkdir()
            assert request(base,'/api/storage/verify',{'id':'ext0'})['ok']
            assert len(request(base,'/api/download-destinations')['roots'])==2
            assert request(base,'/api/storage/download-test',{'id':'ext0','url':url})['ok']
            for _ in range(300):
                runtime=request(base,'/api/storage')['drives'][1]['runtime']
                if not runtime['busy']:break
                time.sleep(.02)
            assert runtime['download_state']=='done',runtime
            copy=request(base,'/api/storage/download-test/data?id=ext0',binary=True)
            assert len(copy)==len(DATA) and hashlib.sha256(copy).digest()==hashlib.sha256(DATA).digest()
            assert request(base,'/api/storage/verify',{'id':'ext0'})['ok']
            assert len(request(base,'/api/download-destinations')['roots'])==2
            assert request(base,'/api/storage/download-test/data?id=ext0',binary=True)==copy
            request(base,'/api/storage/download-test',{'id':'ext0','url':url},code=409)
            assert not list(external.iterdir())
            files=list(moved.glob('caramelo-download-runtime-*.bin'));assert len(files)==1 and files[0].read_bytes()==DATA
            assert len(list(moved.glob('caramelo-queue-*.bin')))==8
            assert len(request(base,'/api/fs/roots')['roots'])==1
            request(base,'/api/exit',{});assert proc.wait(timeout=10)==0
        finally:
            if proc.poll() is None:proc.terminate();proc.wait(timeout=10)
            proc.stderr.close()
    print('test_drive_runtime_api: explicit verification, HTTP download, full streamed SHA256, namespace loss, immutable completed file and internal-root fence passed')
finally:source.shutdown();source.server_close();thread.join()
