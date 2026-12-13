#!/usr/bin/env python3
"""Serve one own test PKG with 64-bit ranges; no directory listing or uploads."""
import argparse,hashlib,http.server,json,os,re,socket,stat
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--file',type=Path,required=True);p.add_argument('--bind',required=True);p.add_argument('--port',type=int,default=0)
p.add_argument('--allow-client',action='append',required=True);p.add_argument('--manifest',type=Path,required=True)
a=p.parse_args();package=a.file.resolve(strict=True);baseline=package.stat();manifest=json.loads(a.manifest.read_text())
if not stat.S_ISREG(baseline.st_mode) or baseline.st_size!=manifest['bytes']:p.error('Fixture/manifest mismatch')
identity=lambda st:(st.st_dev,st.st_ino,st.st_size,st.st_mtime_ns)
route='/caramelo-teste-5gib.pkg';allowed=set(a.allow_client);allowed.add(a.bind)
class Handler(http.server.BaseHTTPRequestHandler):
 def do_HEAD(self):self.serve(False)
 def do_GET(self):self.serve(True)
 def log_message(self,fmt,*args):print(self.address_string(),fmt%args,flush=True)
 def serve(self,body):
  if self.client_address[0] not in allowed:self.send_error(403);return
  if self.path!=route:self.send_error(404);return
  fd=os.open(package,os.O_RDONLY|os.O_NOFOLLOW)
  with os.fdopen(fd,'rb') as f:
   if identity(os.fstat(f.fileno()))!=identity(baseline):self.send_error(409);return
   start,end=0,baseline.st_size-1;value=self.headers.get('Range')
   if value:
    m=re.fullmatch(r'bytes=(\d+)-(\d*)',value)
    if not m:self.send_error(416);return
    start=int(m[1]);end=min(int(m[2]) if m[2] else end,end)
    if start>end:self.send_error(416);return
   self.send_response(206 if value else 200);self.send_header('Content-Type','application/octet-stream')
   self.send_header('Content-Length',str(end-start+1));self.send_header('Accept-Ranges','bytes');self.send_header('ETag','"'+manifest['sha256']+'"')
   self.send_header('Cache-Control','no-store')
   if value:self.send_header('Content-Range',f'bytes {start}-{end}/{baseline.st_size}')
   self.end_headers()
   if not body:return
   f.seek(start);remaining=end-start+1
   try:
    while remaining:
     chunk=f.read(min(262144,remaining))
     if not chunk:break
     self.wfile.write(chunk);remaining-=len(chunk)
   except (BrokenPipeError,ConnectionResetError):pass
server=http.server.ThreadingHTTPServer((a.bind,a.port),Handler)
print(json.dumps({'pid':os.getpid(),'bind':a.bind,'port':server.server_port,'url':f'http://{a.bind}:{server.server_port}{route}','bytes':baseline.st_size,'sha256':manifest['sha256']}),flush=True)
try:server.serve_forever()
except KeyboardInterrupt:pass
finally:server.server_close()
