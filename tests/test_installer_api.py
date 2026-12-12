#!/usr/bin/env python3
"""Real queue/HTTP/orchestrator with a fake OS backend; never installs anything."""
import re
import concurrent.futures,http.server,json,os,socket,struct,subprocess,tempfile,threading,time,urllib.error,urllib.request
from pathlib import Path
import pkg_fixture
ROOT=Path(__file__).resolve().parent.parent
pkg_fixture.REAL=Path('/tmp/caramelo-fixture-not-present.pkg')
raw=bytearray(pkg_fixture.fixture_bytes());raw[:]=raw.replace(b'PSDM00004',b'TEST00001');DATA=bytes(raw)
class Source(http.server.BaseHTTPRequestHandler):
 def log_message(self,*args):pass
 def do_GET(self):
  payload=pkg_fixture.fixture_bytes() if self.path=='/self.pkg' else DATA
  if self.path=='/patch.pkg':
   patch=bytearray(DATA);struct.pack_into('>I',patch,0x78,0x60000000);payload=bytes(patch)
  self.send_response(200);self.send_header('Content-Length',str(len(payload)));self.end_headers();self.wfile.write(payload)
source=http.server.ThreadingHTTPServer(('127.0.0.1',0),Source);threading.Thread(target=source.serve_forever,daemon=True).start()
def request(base,path,body=None,code=200,method=None):
 req=urllib.request.Request(base+path,data=None if body is None else json.dumps(body).encode(),headers={'Content-Type':'application/json','Origin':base},method=method)
 try:r=urllib.request.urlopen(req,timeout=10)
 except urllib.error.HTTPError as e:r=e
 data=r.read();assert r.status==code,(path,r.status,data)
 return json.loads(data)
def wait(base,states):
 for _ in range(200):
  s=request(base,'/api/install/task')
  if s['state'] in states:return s
  time.sleep(.025)
 raise AssertionError(s)
def fetch(url,method='GET',range=None,code=200):
 req=urllib.request.Request(url,method=method,headers={} if range is None else {'Range':range})
 try:r=urllib.request.urlopen(req,timeout=5)
 except urllib.error.HTTPError as e:r=e
 data=r.read();assert r.status==code,(r.status,data)
 return r,data
try:
 for mode in ('normal','cancel','cancel_residual','cancel_check','exists','init','register','start','progress','stop','changed'):
  with tempfile.TemporaryDirectory(prefix='caramelo-install-') as directory:
   temp=Path(directory);internal=temp/'internal';external=temp/'external';internal.mkdir();external.mkdir()
   with socket.socket() as sock:sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
   base=f'http://127.0.0.1:{port}';trace=temp/'trace';urlfile=temp/'url';finish=temp/'finish'
   env=dict(os.environ,PS4DM_INSTALL_FAULT=mode,PS4DM_INSTALL_TRACE=str(trace),PS4DM_INSTALL_URL=str(urlfile),PS4DM_INSTALL_FINISH=str(finish))
   args=[os.environ.get('PS4DM_INSTALLER_TEST_BINARY',str(ROOT/'build/host/test_installer_server')),str(port),str(internal),str(external)]
   proc=subprocess.Popen(args,env=env,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
   try:
    for _ in range(100):
     try:request(base,'/api/install/task');break
     except urllib.error.URLError:time.sleep(.03)
    request(base,'/api/storage/verify',{'id':'ext0'})
    dest=external if mode in ('normal','cancel','cancel_residual','cancel_check') else internal/'downloads'
    task=request(base,'/api/downloads',{'url':f'http://127.0.0.1:{source.server_port}/test.pkg','dir':str(dest)})['id']
    for _ in range(200):
     row=next(d for d in request(base,'/api/state')['downloads'] if d['id']==task)
     if row['state']=='done':break
     time.sleep(.02)
    if mode=='normal':
     for guarded in ('self','patch'):
      guarded_id=request(base,'/api/downloads',{'url':f'http://127.0.0.1:{source.server_port}/{guarded}.pkg','dir':str(internal/'downloads')})['id']
      for _ in range(200):
       item=next(d for d in request(base,'/api/state')['downloads'] if d['id']==guarded_id)
       if item['state']=='done':break
       time.sleep(.02)
      request(base,'/api/install/prepare',{'download_id':guarded_id},409)
      request(base,f'/api/downloads/{guarded_id}',method='DELETE')
    pending=request(base,'/api/install/prepare',{'download_id':task});token=pending['confirmation'];assert not trace.exists()
    request(base,'/api/install/confirm',{'download_id':task,'confirmation':'wrong','confirmed':True},409)
    request(base,'/api/install/confirm',{'download_id':task,'confirmation':token},409)
    request(base,f'/api/downloads/{task}',method='DELETE',code=409)
    if row['external']:request(base,f'/api/downloads/{task}/delete-file',{},409)
    else:request(base,'/api/fs/rename',{'path':row['stored_path'],'name':'moved.pkg'},409)
    request(base,'/api/install/discard',{'confirmation':token});assert not trace.exists()
    pending=request(base,'/api/install/prepare',{'download_id':task});token=pending['confirmation']
    if mode=='changed':
     path=Path(row['stored_path']);blob=bytearray(path.read_bytes());blob[0]=0;path.write_bytes(blob)
     request(base,'/api/install/confirm',{'download_id':task,'confirmation':token,'confirmed':True},409)
     assert not trace.exists();assert request(base,'/api/install/task')['state']=='failed'
     request(base,'/api/exit',{});proc.wait(timeout=10);assert proc.returncode==0
     continue
    request(base,'/api/install/confirm',{'download_id':task,'confirmation':token,'confirmed':True})
    request(base,'/api/install/confirm',{'download_id':task,'confirmation':token,'confirmed':True},409)
    if mode in ('normal','cancel','cancel_residual','cancel_check','stop'):
     s=wait(base,{'running'});assert s['busy'];assert s['progress']['bytes_total']==4294967338
     request(base,'/api/exit',{},409)
     url=urlfile.read_text();assert url.startswith('http://127.0.0.1:')
     if mode=='normal':
      # Accepted socket must wait for a fragmented request, including a gap before its first byte.
      port2=int(url.split(':')[2].split('/')[0])
      with socket.create_connection(('127.0.0.1',port2)) as delayed:
       time.sleep(.1);delayed.sendall(b'GET /package.pkg HTTP/1.1\r\nHost: localhost\r\n')
       time.sleep(.05);delayed.sendall(b'Range: bytes=0-3\r\n\r\n');response=b''
       while part:=delayed.recv(4096):response+=part
       assert response.startswith(b'HTTP/1.1 206 ') and response.endswith(DATA[:4]),response
      r,body=fetch(url,'HEAD');assert not body and int(r.headers['Content-Length'])==len(DATA)
      assert fetch(url)[1]==DATA
      assert fetch(url+'?dp=0&cache=1')[1]==DATA
      marker='DO_NOT_LOG_B35_4d9c'
      assert fetch(url+'?private='+marker+'&return=http://example.invalid/'+marker)[1]==DATA
      assert marker not in (internal/'log.txt').read_text()
      r,body=fetch(url+'?dp=0','HEAD');assert not body and int(r.headers['Content-Length'])==len(DATA)
      assert fetch(url+'?metadata='+('a'*400),range='bytes=0-3',code=206)[1]==DATA[:4]
      # Exercise absolute-form directly; urllib itself normally emits origin-form.
      for target,status in ((url+'?dp=0',200),(url.replace('127.0.0.1','example.invalid'),404),(url.replace('/package.pkg','/other.pkg')+'?dp=0',404),(url.replace('/package.pkg','/package.pkg/../other'),404)):
       with socket.create_connection(('127.0.0.1',port2)) as client:
        client.sendall(('GET '+target+' HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n').encode());response=b''
        while part:=client.recv(65536):response+=part
        assert response.startswith(f'HTTP/1.1 {status} '.encode()),response[:400]
        if status==200:assert response.split(b'\r\n\r\n',1)[1]==DATA
      assert fetch(url,range='bytes=0-3',code=206)[1]==DATA[:4]
      assert fetch(url,range='bytes=7-',code=206)[1]==DATA[7:]
      assert fetch(url,range='bytes=-9',code=206)[1]==DATA[-9:]
      for invalid in ('bytes=99999999-','bytes=3-1','bytes=0-1,4-5','bytes=184467440737095516160-','bytes=-0'):
       fetch(url,range=invalid,code=416)
      fetch(url.replace('/package.pkg','/../queue.json'),code=404);fetch(url,'POST',code=405)
      # One slow reader must not block other readers or the main control API.
      port2=int(url.split(':')[2].split('/')[0]);slow=socket.create_connection(('127.0.0.1',port2));slow.sendall(b'GET /package.pkg HTTP/1.1\r\n')
      with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:
       assert all(v==DATA[:64] for v in pool.map(lambda _:fetch(url,range='bytes=0-63',code=206)[1],range(6)))
      assert request(base,'/api/state')['build']==int(re.search(r'PSDM_BUILD (\d+)',(ROOT/'src/version.h').read_text())[1]);slow.close()
      finish.touch();s=wait(base,{'system_reported'});assert s['system_exists'] and not s['busy']
      assert s['progress']['bytes_total']==5368709120
      assert Path(row['stored_path']).read_bytes()==DATA
     else:
      request(base,'/api/install/cancel',{})
      expected={'stop':'failed','cancel':'cancelled','cancel_residual':'cancelled_pending_cleanup','cancel_check':'cancelled_unverified'}[mode]
      s=wait(base,{expected});assert s['state']==expected
      assert s['busy']==(mode=='stop')
      assert s['cancel_requested']==(mode=='stop')
      assert s['cancel_transfer_stopped']==(mode!='stop')
      if mode!='stop':
       assert Path(row['stored_path']).read_bytes()==DATA
       assert s['title_checked']==(mode!='cancel_check')
       assert s['title_present']==(mode=='cancel_residual')
       if mode=='cancel_check':assert s['title_check_error']=='0xffffffef'
    else:
     s=wait(base,{'failed'});assert not s['busy']
    events=trace.read_text().splitlines()
    notice=(internal/'log.txt').read_text().count('notify: Caramelo: cancelamento concluido.')
    assert notice==(1 if mode=='cancel' else 0),(mode,notice)
    if mode=='cancel_residual':assert 'titulo continua registrado no PS4' in (internal/'log.txt').read_text()
    if mode=='cancel_check':assert 'conferencia do registro do titulo pendente' in (internal/'log.txt').read_text()
    if mode=='exists':assert s['title_checked'] and s['title_present'] and s['task_id']==-1
    if mode in ('exists','init'):assert 'register' not in events
    else:assert events.count('register')==1
    if mode in ('start','progress','cancel','cancel_residual','cancel_check'):assert 'stop' in events and 'unregister' in events
    if mode=='normal':assert 'stop' not in events and 'unregister' not in events
    if mode=='stop':
     request(base,'/api/exit',{},409);proc.terminate();proc.wait(timeout=10)
    else:request(base,'/api/exit',{});proc.wait(timeout=10);assert proc.returncode==0
    # A refused stop must survive reopening as interrupted, without new backend calls.
    if mode=='stop':
     old=trace.read_text();proc=subprocess.Popen(args,env=env,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
     for _ in range(100):
      try:s=request(base,'/api/install/task');break
      except urllib.error.URLError:time.sleep(.03)
     assert s['state']=='interrupted' and s['task_id']==77
     request(base,'/api/install/prepare',{'download_id':task},409);assert trace.read_text()==old
     request(base,f'/api/downloads/{task}',method='DELETE',code=409)
     request(base,'/api/install/acknowledge',{},409)
     request(base,'/api/install/acknowledge',{'checked_in_ps4':True});assert trace.read_text()==old
     assert request(base,'/api/install/task')['state']=='idle'
     request(base,f'/api/downloads/{task}',method='DELETE')
     request(base,'/api/exit',{});proc.wait(timeout=10)
   finally:
    if proc.poll() is None:proc.terminate();proc.wait(timeout=10)
 print('installer_api: confirmation, source pinning, HEAD/Range/concurrency, 64-bit mocked progress, existing/self safeguards, errors/cancellation and interrupted-task journal passed; NO real installs')
finally:source.shutdown();source.server_close()
