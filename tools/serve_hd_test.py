#!/usr/bin/env python3
"""Serve only a deterministic test file and its manifest; no filesystem browsing."""
import argparse
import hashlib
import http.server
import json
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--bind',default='127.0.0.1')
p.add_argument('--port',type=int,default=8131)
p.add_argument('--size-mib',type=int,default=16)
a=p.parse_args()
if not 1<=a.size_mib<=64:p.error('size-mib must be between 1 and 64')
size=a.size_mib*1024*1024
body=(bytes(range(251))*((size//251)+1))[:size]
manifest={'path':'/caramelo-hd-teste.bin','bytes':size,'sha256':hashlib.sha256(body).hexdigest()}
class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        path=self.path.split('?',1)[0]
        if path==manifest['path']:data=body;kind='application/octet-stream'
        elif path=='/manifest.json':data=json.dumps(manifest).encode();kind='application/json'
        else:self.send_error(404);return
        self.send_response(200);self.send_header('Content-Type',kind)
        self.send_header('Content-Length',str(len(data)));self.send_header('Cache-Control','no-store');self.end_headers()
        try:self.wfile.write(data)
        except (BrokenPipeError,ConnectionResetError):pass
server=http.server.ThreadingHTTPServer((a.bind,a.port),Handler)
print(json.dumps({'bind':a.bind,'port':server.server_port,**manifest}),flush=True)
try:server.serve_forever()
except KeyboardInterrupt:pass
finally:server.server_close()
