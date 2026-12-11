#!/usr/bin/env python3
"""Serve a deterministic file with HTTP ranges and SHA-256; no filesystem browsing."""
import argparse
import hashlib
import http.server
import json
import re
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--bind',default='127.0.0.1')
p.add_argument('--port',type=int,default=8131)
p.add_argument('--size-mib',type=int,default=96)
a=p.parse_args()
if not 1<=a.size_mib<=8192:p.error('size-mib must be between 1 and 8192')
size=a.size_mib*1024*1024
block=bytes(range(251))*4096
h=hashlib.sha256()
for off in range(0,size,len(block)):h.update(block[:min(len(block),size-off)])
manifest={'path':'/caramelo-hd-teste.bin','bytes':size,'sha256':h.hexdigest()}
class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        path=self.path.split('?',1)[0]
        if path=='/manifest.json':
            data=json.dumps(manifest).encode();self.send_response(200);self.send_header('Content-Type','application/json')
            self.send_header('Content-Length',str(len(data)));self.end_headers();self.wfile.write(data);return
        if path!=manifest['path']:self.send_error(404);return
        start,end=0,size-1;value=self.headers.get('Range')
        if value:
            match=re.fullmatch(r'bytes=(\d+)-(\d*)',value)
            if not match:self.send_error(416);return
            start=int(match[1]);end=min(int(match[2]) if match[2] else end,end)
            if start>end:self.send_error(416);return
        self.send_response(206 if value else 200);self.send_header('Content-Type','application/octet-stream')
        self.send_header('Content-Length',str(end-start+1));self.send_header('Accept-Ranges','bytes')
        self.send_header('ETag',f'"{manifest["sha256"]}"');self.send_header('Cache-Control','no-store')
        if value:self.send_header('Content-Range',f'bytes {start}-{end}/{size}')
        self.end_headers()
        try:
            off=start
            while off<=end:
                at=off%len(block);n=min(len(block)-at,end-off+1);self.wfile.write(block[at:at+n]);off+=n
        except (BrokenPipeError,ConnectionResetError):pass
server=http.server.ThreadingHTTPServer((a.bind,a.port),Handler)
print(json.dumps({'bind':a.bind,'port':server.server_port,**manifest}),flush=True)
try:server.serve_forever()
except KeyboardInterrupt:pass
finally:server.server_close()
