#!/usr/bin/env python3
"""Normal queue on preserved external objects: >64 MiB, ranges, restart and isolation."""
import hashlib
import http.server
import json
import os
from pathlib import Path
import socket
import subprocess
import tempfile
import threading
import time
import urllib.request
import urllib.error
ROOT=Path(__file__).resolve().parent.parent
BLOCK=bytes(range(256))*256
BIG=96*1024*1024
SMALL=24*1024*1024
ranges=[]
class Source(http.server.BaseHTTPRequestHandler):
    def log_message(self,*args):pass
    def do_GET(self):
        size=BIG if self.path.startswith('/big') else SMALL
        if self.path.startswith('/html'):
            data=b'<html><body>login</body></html>';self.send_response(200)
            self.send_header('Content-Type','text/html');self.send_header('Content-Length',str(len(data)));self.end_headers();self.wfile.write(data);return
        start,end=0,size-1
        value=self.headers.get('Range')
        if value:
            start,end=map(int,value.removeprefix('bytes=').split('-'));end=min(end,size-1);ranges.append((start,end))
        self.send_response(206 if value else 200)
        self.send_header('Content-Length',str(end-start+1));self.send_header('Content-Type','application/octet-stream')
        self.send_header('ETag','"stable-queue-fixture"')
        if value:self.send_header('Content-Range',f'bytes {start}-{end}/{size}')
        self.end_headers()
        try:
            for off in range(start,end+1,len(BLOCK)):
                n=min(len(BLOCK),end+1-off);shift=off%256;data=(BLOCK[shift:]+BLOCK[:shift])[:n]
                self.wfile.write(data)
                if self.path.startswith('/slow'):self.wfile.flush();time.sleep(.006)
        except (BrokenPipeError,ConnectionResetError):pass
source=http.server.ThreadingHTTPServer(('127.0.0.1',0),Source)
threading.Thread(target=source.serve_forever,daemon=True).start()
def request(base,path,body=None,code=200,binary=False,method=None):
    req=urllib.request.Request(base+path,data=None if body is None else json.dumps(body).encode(),method=method,headers={'Content-Type':'application/json','Origin':base})
    try:r=urllib.request.urlopen(req,timeout=20)
    except urllib.error.HTTPError as e:r=e
    assert r.status==code,(path,r.status,r.read())
    data=r.read();return data if binary else json.loads(data)
def wait(base,id,states=('done',),timeout=40):
    until=time.monotonic()+timeout
    while time.monotonic()<until:
        state=next(d for d in request(base,'/api/state')['downloads'] if d['id']==id)
        if state['state'] in states:return state
        assert state['state']!='failed',state
        time.sleep(.05)
    raise AssertionError(state)
def integrity(path,size):
    h=hashlib.sha256();expected=hashlib.sha256()
    with path.open('rb') as f:
        while data:=f.read(1024*1024):h.update(data)
    for _ in range(size//len(BLOCK)):expected.update(BLOCK)
    assert path.stat().st_size==size and h.digest()==expected.digest(),path
    return h.hexdigest()
try:
    with tempfile.TemporaryDirectory(prefix='caramelo-queue-') as temp:
        temp=Path(temp);internal=temp/'internal';external=temp/'external';internal.mkdir();external.mkdir()
        with socket.socket() as sock:sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
        base=f'http://127.0.0.1:{port}';url=f'http://127.0.0.1:{source.server_port}'
        proc=None
        def launch():
            p=subprocess.Popen([os.environ.get('PS4DM_QUEUE_SERVER',str(ROOT/'build/host/test_drive_runtime_server')),str(port),str(internal),str(external)],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
            for _ in range(120):
                try:request(base,'/api/state');return p
                except (ConnectionError,urllib.error.URLError):time.sleep(.05)
            raise AssertionError(p.stderr.read().decode())
        def add(path,name='teste.pkg',code=200):
            return request(base,'/api/downloads',{'url':url+path,'dir':str(external),'name':name,'connections':4},code=code)
        def stop():
            request(base,'/api/exit',{});proc.wait(timeout=15);assert proc.returncode==0,proc.stderr.read().decode()
        try:
            proc=launch()
            assert len(request(base,'/api/fs/roots')['roots'])==1
            assert len(request(base,'/api/download-destinations')['roots'])==1
            add('/big',code=400)
            assert request(base,'/api/storage/verify',{'id':'ext0'})['ok']
            dest=request(base,'/api/download-destinations')['roots'];assert len(dest)==2 and dest[1]['available_slots']==8
            # Live namespace disappears. Data still goes to the original inode, never to a replacement directory.
            pinned=temp/'pinned';external.rename(pinned);external.mkdir()
            first=add('/big')['id'];done=wait(base,first)
            physical=pinned/Path(done['stored_path']).name
            sha=integrity(physical,BIG)
            assert done['external'] and done['ranges'] and done['conns']==4 and done['accepted']>1,done
            copy=request(base,f'/api/download-data?id={first}',binary=True);assert len(copy)==BIG and hashlib.sha256(copy).hexdigest()==sha
            assert not list(external.iterdir())
            # A web page must not truncate an older completed object.
            bad=add('/html')['id'];wait(base,bad,('failed',));assert integrity(physical,BIG)==sha
            # Pause, graceful shutdown and reopening: same external inode and real range resume.
            slow=add('/slow')['id'];wait(base,slow,('running',))
            time.sleep(.35);request(base,f'/api/downloads/{slow}/pause',{})
            paused=wait(base,slow,('paused',));assert 0<paused['done']<SMALL,paused
            prior=paused['done'];stored=Path(paused['stored_path']).name;ino=(pinned/stored).stat().st_ino
            stop();external.rmdir();pinned.rename(external)
            proc=launch();state=wait(base,slow,('paused',));assert state['done']==prior,state
            assert request(base,'/api/storage/verify',{'id':'ext0'})['ok']
            request(base,f'/api/downloads/{slow}/resume',{})
            finished=wait(base,slow);assert (external/stored).stat().st_ino==ino
            integrity(external/stored,SMALL);assert any(a>0 and b-a>0 for a,b in ranges)
            # Completed data survives verification and restart; alternate requested name does not overwrite it.
            assert integrity(external/physical.name,BIG)==sha
            cancelled=add('/slow','cancelar.pkg')['id'];wait(base,cancelled,('running',));time.sleep(.15)
            snapshot=next(d for d in request(base,'/api/state')['downloads'] if d['id']==cancelled)
            request(base,f'/api/downloads/{cancelled}',method='DELETE')
            for _ in range(200):
                if not any(d['id']==cancelled for d in request(base,'/api/state')['downloads']):break
                time.sleep(.05)
            else:raise AssertionError('cancel did not finish')
            assert (external/Path(snapshot['stored_path']).name).stat().st_size==0
            # Subdirectory and system app paths never become queue destinations.
            for path in (str(external/'..'),str(external/'sub'),'/mnt/ext0/user/app'):
                request(base,'/api/downloads',{'url':url+'/big','dir':path},code=400)
            assert len(request(base,'/api/fs/roots')['roots'])==1
            # Missing/replaced data on reopening must fail closed, never truncate the replacement.
            stale=add('/slow','identidade.pkg')['id'];wait(base,stale,('running',));time.sleep(.15)
            request(base,f'/api/downloads/{stale}/pause',{});paused=wait(base,stale,('paused',))
            stale_path=external/Path(paused['stored_path']).name
            remaining=request(base,'/api/download-destinations')['roots'][1]['available_slots']
            for _ in range(remaining):
                failed=add('/html')['id'];wait(base,failed,('failed',))
            add('/big',code=400)
            assert integrity(external/physical.name,BIG)==sha
            stop();stale_path.rename(stale_path.with_suffix('.preserved'));stale_path.write_bytes(b'replacement must survive')
            proc=launch();request(base,'/api/storage/verify',{'id':'ext0'})
            request(base,f'/api/downloads/{stale}/resume',{});wait(base,stale,('failed',))
            assert stale_path.read_bytes()==b'replacement must survive'
            assert integrity(external/physical.name,BIG)==sha
            # Completed own-object deletion: durable intent, content release, then unlink at next bootstrap.
            request(base,f'/api/downloads/{stale}/delete-file',{},code=409)
            request(base,'/api/downloads/999999/delete-file',{},code=409)
            erased=request(base,f'/api/downloads/{first}/delete-file',{})
            assert erased=={'ok':True,'content_released':True,'unlink_on_reopen':True},erased
            assert (external/physical.name).exists() and (external/physical.name).stat().st_size==0
            assert next(d for d in request(base,'/api/state')['downloads'] if d['id']==first)['delete_pending']
            request(base,f'/api/download-data?id={first}',code=409)
            request(base,f'/api/downloads/{first}',method='DELETE',code=409)
            integrity(external/stored,SMALL)
            stop();proc=launch()
            assert not (external/physical.name).exists()
            assert not any(d['id']==first for d in request(base,'/api/state')['downloads'])
            integrity(external/stored,SMALL)
            # A path replaced by a symlink before pending deletion is never followed or unlinked.
            request(base,'/api/storage/verify',{'id':'ext0'})
            hardlink=external/'hardlink-control.bin';os.link(external/stored,hardlink)
            request(base,f'/api/downloads/{slow}/delete-file',{},code=409)
            integrity(hardlink,SMALL);integrity(external/stored,SMALL)
            stop();proc=launch();integrity(hardlink,SMALL);integrity(external/stored,SMALL)
            hardlink.unlink();request(base,'/api/storage/verify',{'id':'ext0'})
            request(base,f'/api/downloads/{slow}/delete-file',{})
            stop();survivor=external/stored;preserved=survivor.with_suffix('.zero-preserved')
            survivor.rename(preserved);survivor.symlink_to(stale_path)
            proc=launch()
            assert survivor.is_symlink() and stale_path.read_bytes()==b'replacement must survive'
            assert any(d['id']==slow and d['delete_pending'] for d in request(base,'/api/state')['downloads'])
            stop();survivor.unlink();preserved.rename(survivor)
            proc=launch();assert not survivor.exists()
            stop();proc=None
            print(json.dumps({'result':'passed','bytes':BIG,'sha256':sha,'ranges':len(ranges),'pause_restart_resume':True,'isolation':True,'cancel':True,'exhaustion_preserves_completed':True,'stale_inode_refused':True,'completed_content_release':True,'deferred_unlink':True,'replacement_symlink_preserved':True,'hardlink_preserved':True}))
        finally:
            if proc and proc.poll() is None:proc.terminate();proc.wait(timeout=15)
finally:source.shutdown();source.server_close()
