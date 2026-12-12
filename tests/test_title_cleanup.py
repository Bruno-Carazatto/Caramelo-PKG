#!/usr/bin/env python3
"""Real source pin/parser/queue and typed removal API; OS uninstall is a host fake.
Sparse metadata-only PKGs below are intentionally not installable console content.
"""
import json,os,socket,struct,subprocess,tempfile,time,urllib.error,urllib.request
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
SIZE=539885568

def fixture(path,variant='normal'):
 cid='IV0000-CRML00003_00-CARAMELOCANCEL01'
 fields={'TITLE':'Caramelo - Teste de cancelamento','TITLE_ID':'CRML00003','CONTENT_ID':cid,'APP_VER':'1.00','CATEGORY':'gd'}
 if variant=='other_title':fields['TITLE_ID']='CRML00002';cid=fields['CONTENT_ID']=cid.replace('CRML00003','CRML00002')
 if variant=='other_content':cid=fields['CONTENT_ID']=cid.replace('CANCEL01','CANCEL02')
 if variant=='other_version':fields['APP_VER']='1.01'
 if variant=='other_category':fields['CATEGORY']='gp'
 if variant=='other_name':fields['TITLE']='Other fixture'
 keys=bytearray();values=bytearray();entries=bytearray()
 for key,value in fields.items():
  data=value.encode()+b'\0';entries+=struct.pack('<HHIII',len(keys),0x204,len(data),len(data),len(values));keys+=key.encode()+b'\0';values+=data
 sfo=struct.pack('<4sIIII',b'\0PSF',0x101,20+len(entries),20+len(entries)+len(keys),len(fields))+entries+keys+values
 data=bytearray(16384);data[:4]=b'\x7fCNT';data[0x40:0x40+len(cid)]=cid.encode()
 struct.pack_into('>I',data,0x10,1);struct.pack_into('>I',data,0x18,8192);struct.pack_into('>I',data,0x74,0x1a)
 size=SIZE-1 if variant=='other_size' else SIZE
 struct.pack_into('>Q',data,0x430,size);struct.pack_into('>I',data,8192,0x1000);struct.pack_into('>II',data,8208,8256,len(sfo));data[8256:8256+len(sfo)]=sfo
 with path.open('wb') as f:f.write(data);f.truncate(size)
 return bytes(data),size

def request(base,path,body=None,code=200,method=None):
 req=urllib.request.Request(base+path,data=None if body is None else json.dumps(body).encode(),headers={'Origin':base,'Content-Type':'application/json'},method=method)
 try:r=urllib.request.urlopen(req,timeout=10)
 except urllib.error.HTTPError as e:r=e
 data=r.read();assert r.status==code,(path,r.status,data);return json.loads(data)

def command(prefix,action,**kw):
 reply=Path(str(prefix)+'.reply');reply.unlink(missing_ok=True)
 pending=Path(str(prefix)+'.pending');pending.write_text(json.dumps(dict(action=action,**kw)));pending.replace(str(prefix)+'.request')
 for _ in range(400):
  if reply.exists():
   try:return json.loads(reply.read_text())
   except json.JSONDecodeError:pass
  time.sleep(.01)
 raise AssertionError('typed harness timeout')

modes=('normal','test_absent','test_query_error','test_remove_error','test_post_error','test_sticky','init','changed','journal_error','expired','thread_error','review_restart','other_title','other_content','other_version','other_category','other_size','other_name')
for mode in modes:
 with tempfile.TemporaryDirectory(prefix='caramelo-title-') as directory:
  temp=Path(directory);internal=temp/'internal';external=temp/'external';internal.mkdir();external.mkdir();downloads=internal/'downloads';state=internal/'state';downloads.mkdir();state.mkdir()
  path=downloads/'test.pkg';before,size=fixture(path,mode);sentinel=downloads/'keep.txt';sentinel.write_bytes(b'PRESERVE');inode=path.stat().st_ino
  row=dict(id=21,url='https://example.invalid/own-test.pkg',dir=str(downloads),name=path.name,state='done',size=size,done=size,conns=4)
  (state/'queue.json').write_text(json.dumps(dict(next_id=22,downloads=[row])))
  with socket.socket() as sock:sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
  base=f'http://127.0.0.1:{port}';prefix=temp/'control';trace=temp/'trace'
  env=dict(os.environ,PS4DM_INSTALL_FAULT=mode,PS4DM_INSTALL_TRACE=str(trace))
  if mode=='thread_error':env['PS4DM_TITLE_THREAD_FAIL']='1'
  proc=subprocess.Popen([os.environ.get('PS4DM_TITLE_TEST_BINARY',str(ROOT/'build/host/test_title_cleanup_server')),str(port),str(internal),str(external),str(prefix)],env=env,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
  try:
   for _ in range(200):
    try:request(base,'/api/install/task');break
    except urllib.error.URLError:time.sleep(.02)
   assert not command(prefix,'prepare',id=999)['ok'];assert not trace.exists()
   if mode=='normal':
    token=request(base,'/api/install/prepare',{'download_id':21})['confirmation'];assert not command(prefix,'prepare')['ok'];request(base,'/api/install/discard',{'confirmation':token});assert not trace.exists()
   review=command(prefix,'prepare')
   if mode.startswith('other_'):
    assert not review['ok'],(mode,review);assert not trace.exists()
   else:
    assert review['ok'],(mode,review);assert not trace.exists()
    assert not command(prefix,'confirm',consent=False)['ok'];assert not command(prefix,'wrong_id')['ok'];assert not command(prefix,'confirm',consent=True,wrong_token=True)['ok'];assert not trace.exists()
    request(base,'/api/downloads/21',code=409,method='DELETE')
    request(base,'/api/fs/rename',{'path':str(path),'name':'moved.pkg'},409)
    request(base,'/api/install/prepare',{'download_id':21},409)
    assert command(prefix,'discard')['ok'];assert not command(prefix,'confirm',consent=True)['ok'];assert not trace.exists()
    assert command(prefix,'prepare')['ok']
    if mode=='expired':assert command(prefix,'expire')['ok']
    if mode=='changed':
     with path.open('r+b') as f:f.write(b'BAD!')
    if mode=='journal_error':(state/'test-title-cleanup.json.tmp').mkdir()
    if mode=='review_restart':
     request(base,'/api/exit',{});proc.wait(timeout=10);assert trace.read_text().splitlines()==['close']
     proc=subprocess.Popen([os.environ.get('PS4DM_TITLE_TEST_BINARY',str(ROOT/'build/host/test_title_cleanup_server')),str(port),str(internal),str(external),str(prefix)],env=env,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
     time.sleep(.2);assert not command(prefix,'confirm',consent=True)['ok'];assert trace.read_text().splitlines()==['close']
    else:
     result=command(prefix,'confirm',consent=True)
     if mode in ('changed','journal_error','expired','thread_error'):assert not result['ok'] and not trace.exists(),(mode,result)
     else:
      assert result['ok'],result
      assert not command(prefix,'confirm',consent=True)['ok']
      for _ in range(300):
       status=request(base,'/api/install/task')['test_title_cleanup']
       if not status['running']:break
       time.sleep(.02)
      expected={'normal':'done','test_absent':'done','test_query_error':'failed','test_remove_error':'failed','test_post_error':'unverified','test_sticky':'pending','init':'failed'}[mode]
      assert status['state']==expected,(mode,status)
      events=trace.read_text().splitlines();assert 'register' not in events and 'stop' not in events and 'unregister' not in events
      calls=events.count('test-uninstall');assert calls==(0 if mode in ('test_absent','test_query_error','init') else 1),(mode,events)
      if expected=='done':assert status['title_checked'] and not status['title_present']
      if mode=='test_sticky':assert status['title_present']
      if mode=='test_post_error':assert not status['title_checked']
      assert json.loads((state/'test-title-cleanup.json').read_text())['state']==expected
   assert path.stat().st_ino==inode and path.stat().st_size==size and sentinel.read_bytes()==b'PRESERVE'
   with path.open('rb') as f:after=f.read(len(before))
   assert after==(b'BAD!'+before[4:] if mode=='changed' else before)
   rows=request(base,'/api/state')['downloads'];assert len(rows)==1 and rows[0]['id']==21 and rows[0]['state']=='done' and not rows[0]['delete_pending']
   request(base,'/api/exit',{});proc.wait(timeout=10);assert proc.returncode==0,proc.stderr.read().decode()
  finally:
   if proc.poll() is None:proc.terminate();proc.wait(timeout=10)
   stderr=proc.stderr.read().decode();assert not stderr,(mode,stderr)
 print('title-cleanup:',mode,'passed')
print('Typed title cleanup: fixed title, separate consent, no auto replay, real source pin/metadata/queue preserved; OS backend mocked.')
