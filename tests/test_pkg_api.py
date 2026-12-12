#!/usr/bin/env python3
"""Completed own package metadata via internal and pinned external queue; probe is non-installing."""
import hashlib,http.server,json,socket,subprocess,tempfile,threading,time,urllib.request,urllib.error
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
from pkg_fixture import fixture_bytes
DATA=fixture_bytes()
class Source(http.server.BaseHTTPRequestHandler):
 def log_message(self,*args):pass
 def do_GET(self):
  data=DATA if self.path=='/own.pkg' else b'not a PKG'*2048
  start,end=0,len(data)-1;value=self.headers.get('Range')
  if value:start,end=map(int,value.removeprefix('bytes=').split('-'));end=min(end,len(data)-1)
  self.send_response(206 if value else 200);self.send_header('Content-Type','application/octet-stream');self.send_header('Content-Length',str(end-start+1))
  if value:self.send_header('Content-Range',f'bytes {start}-{end}/{len(data)}')
  self.end_headers();self.wfile.write(data[start:end+1])
source=http.server.ThreadingHTTPServer(('127.0.0.1',0),Source);threading.Thread(target=source.serve_forever,daemon=True).start()
def request(base,path,body=None,code=200):
 r=urllib.request.Request(base+path,data=None if body is None else json.dumps(body).encode(),headers={'Content-Type':'application/json','Origin':base})
 try:response=urllib.request.urlopen(r,timeout=15)
 except urllib.error.HTTPError as e:response=e
 assert response.status==code,(path,response.status,response.read())
 payload=response.read()
 if code==404:
  assert payload==b'not found',payload
  return None
 return json.loads(payload)
try:
 with tempfile.TemporaryDirectory(prefix='caramelo-pkg-api-') as temp:
  temp=Path(temp);internal=temp/'internal';external=temp/'external';internal.mkdir();external.mkdir()
  with socket.socket() as sock:sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
  base=f'http://127.0.0.1:{port}'
  proc=subprocess.Popen([str(ROOT/'build/host/test_drive_runtime_server'),str(port),str(internal),str(external)],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
  try:
   for _ in range(100):
    try:status=request(base,'/api/install/status');break
    except (ConnectionError,urllib.error.URLError):time.sleep(.05)
   else:raise AssertionError('fixture not started')
   assert not status['probed'] and not status['install_enabled'] and status['tasks_registered']==0
   status=request(base,'/api/install/probe',{});assert status['probed'] and not status['install_enabled'] and status['tasks_registered']==0
   request(base,'/api/install/start',{},code=404)
   request(base,'/api/downloads/99999/pkg-info',code=409)
   request(base,'/api/storage/verify',{'id':'ext0'})
   for directory in (str(external),str(internal/'downloads')):
    task=request(base,'/api/downloads',{'url':f'http://127.0.0.1:{source.server_port}/own.pkg','dir':directory,'connections':4})
    for _ in range(200):
     d=next(x for x in request(base,'/api/state')['downloads'] if x['id']==task['id'])
     if d['state']=='done':break
     assert d['state']!='failed',d;time.sleep(.03)
    else:raise AssertionError('download did not complete')
    path=Path(d['stored_path']);before=hashlib.sha256(path.read_bytes()).hexdigest()
    info=request(base,f'/api/downloads/{d["id"]}/pkg-info')['package']
    assert info['title_id']=='PSDM00004' and info['app_version']=='0.40' and info['size']==len(DATA) and info['is_self']
    assert info['inspection_only'] and not info['signature_checked'] and not info['install_available']
    assert before==hashlib.sha256(path.read_bytes()).hexdigest()==hashlib.sha256(DATA).hexdigest()
    if d['external']:
     request(base,f'/api/downloads/{d["id"]}/delete-file',{})
     request(base,f'/api/downloads/{d["id"]}/pkg-info',code=409)
   task=request(base,'/api/downloads',{'url':f'http://127.0.0.1:{source.server_port}/invalid.bin','dir':str(internal/'downloads')})
   for _ in range(200):
    d=next(x for x in request(base,'/api/state')['downloads'] if x['id']==task['id'])
    if d['state']=='done':break
    time.sleep(.03)
   request(base,f'/api/downloads/{task["id"]}/pkg-info',code=409)
   assert not request(base,'/api/state')['capabilities']['install']
   request(base,'/api/exit',{});proc.wait(timeout=10);assert proc.returncode==0
   print('pkg_api: internal/external completed PKGs, unchanged SHA256, deleted/invalid refusal and non-installing probe passed')
  finally:
   if proc.poll() is None:proc.terminate();proc.wait(timeout=10)
finally:source.shutdown();source.server_close()
