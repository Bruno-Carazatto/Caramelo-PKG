#!/usr/bin/env python3
"""Real typed cleanup API + HTTP queue/filesystem; no platform installer needed."""
import hashlib,http.server,json,os,socket,subprocess,tempfile,threading,time,urllib.request,urllib.error
from pathlib import Path
from pkg_fixture import fixture_bytes
ROOT=Path(__file__).resolve().parent.parent
DATA=fixture_bytes()
class Source(http.server.BaseHTTPRequestHandler):
 def log_message(self,*args):pass
 def do_GET(self):
  a,b=0,len(DATA)-1;r=self.headers.get('Range')
  if r:a,b=map(int,r.removeprefix('bytes=').split('-'));b=min(b,len(DATA)-1)
  self.send_response(206 if r else 200);self.send_header('Content-Length',str(b-a+1))
  if r:self.send_header('Content-Range',f'bytes {a}-{b}/{len(DATA)}')
  self.end_headers();self.wfile.write(DATA[a:b+1])
source=http.server.ThreadingHTTPServer(('127.0.0.1',0),Source);threading.Thread(target=source.serve_forever,daemon=True).start()
try:
 with tempfile.TemporaryDirectory(prefix='caramelo-native-clean-') as folder:
  temp=Path(folder);internal=temp/'internal';external=temp/'external';internal.mkdir();external.mkdir()
  sentinel=external/'unrelated.pkg';sentinel.write_bytes(b'preserve unrelated data')
  installed=internal/'installed-app.pkg';installed.write_bytes(DATA)
  with socket.socket() as s:s.bind(('127.0.0.1',0));port=s.getsockname()[1]
  base=f'http://127.0.0.1:{port}';control=temp/'control';args=[os.environ.get('PS4DM_CLEANUP_TEST_BINARY',str(ROOT/'build/host/test_native_cleanup_server')),str(port),str(internal),str(external),str(control)]
  def api(path,body=None,code=200):
   req=urllib.request.Request(base+path,data=None if body is None else json.dumps(body).encode(),headers={'Content-Type':'application/json','Origin':base})
   try:r=urllib.request.urlopen(req,timeout=10)
   except urllib.error.HTTPError as e:r=e
   data=r.read();assert r.status==code,(path,r.status,data);return json.loads(data)
  def command(action,id=0):
   reply=control.with_suffix('.reply');reply.unlink(missing_ok=True)
   tmp=control.with_suffix('.tmp');tmp.write_text(json.dumps({'action':action,'id':id}));tmp.replace(control.with_suffix('.request'))
   for _ in range(200):
    if reply.exists():
     try:return json.loads(reply.read_text())
     except json.JSONDecodeError:pass
    time.sleep(.01)
   raise AssertionError('typed cleanup command timed out')
  def start():
   p=subprocess.Popen(args,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
   for _ in range(100):
    try:api('/api/state');return p
    except urllib.error.URLError:time.sleep(.03)
   raise AssertionError('server startup')
  def stop():api('/api/exit',{});proc.wait(timeout=10);assert proc.returncode==0
  proc=start()
  try:
   api('/api/storage/verify',{'id':'ext0'})
   id=api('/api/downloads',{'url':f'http://127.0.0.1:{source.server_port}/own.pkg','dir':str(external)})['id']
   for _ in range(200):
    row=next(d for d in api('/api/state')['downloads'] if d['id']==id)
    if row['state']=='done':break
    time.sleep(.03)
   else:raise AssertionError(row)
   file=Path(row['stored_path']);assert file.read_bytes()==DATA
   assert not command('review',99999)['ok']
   for mutation in ('wrong_inode','wrong_size'):
    assert command('review',id)['ok'];assert command(mutation)['ok'];assert not command('delete')['ok'];assert file.read_bytes()==DATA
    assert not next(d for d in api('/api/state')['downloads'] if d['id']==id)['delete_pending']
   assert command('review',id)['ok'];assert command('pin',id)['ok'];assert not command('delete')['ok'];assert command('unpin')['ok'];assert file.read_bytes()==DATA
   # After reopening, queue reads work but write verification must precede cleanup.
   stop();proc=start();assert command('review',id)['ok'];assert not command('delete')['ok'];assert file.read_bytes()==DATA
   api('/api/storage/verify',{'id':'ext0'});assert command('delete')['ok'];assert file.stat().st_size==0
   row=next(d for d in api('/api/state')['downloads'] if d['id']==id);assert row['delete_pending'] and row['done']==row['size']==0
   api('/api/download-data?id='+str(id),code=409)
   assert not command('delete')['ok']
   stop();proc=start();assert not file.exists();assert not any(d['id']==id for d in api('/api/state')['downloads'])
   assert installed.read_bytes()==DATA and sentinel.read_bytes()==b'preserve unrelated data'
   stop()
   print('native_cleanup_api: stale identity/size and pin refusal, write verification, content release, deferred unlink on reopen, unrelated/installed copies preserved; real typed backend passed')
  finally:
   if proc.poll() is None:proc.terminate();proc.wait(timeout=10)
finally:source.shutdown();source.server_close()
