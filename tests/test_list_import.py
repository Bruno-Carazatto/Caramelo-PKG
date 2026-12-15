#!/usr/bin/env python3
"""Local HTTP integration: preview/consent, limits, malformed batches, cancellation."""
import http.server,threading,subprocess,json,os
binary=os.environ.get('PS4DM_LIST_IMPORT_BINARY','build/host/test_list_import')
base={'url':'https://example.com/base.pkg','name':'Keep base'}
valid=json.dumps({'items':[base,{'url':'https://example.com/a.pkg','name':'Own A'},{'url':'https://example.com/b.pkg','name':'Own B'}]}).encode()
bodies={'/valid':valid,'/duplicate':json.dumps({'items':[base,base]}).encode(),'/invalid':json.dumps({'items':[{'url':'https://example.com/new.pkg'},{'url':'javascript:bad'}]}).encode(),'/empty':b'{"items":[]}', '/nul':valid+b'\0junk','/html':b'<html>not a list</html>','/truncated':valid,'/unknown':b' '*70000,'/large':b' '*70000,'/partial':valid,'/control':json.dumps({'items':[{'url':'https://example.com/a.pkg','name':'bad\nname'}]}).encode(),'/records':json.dumps({'items':[base]*201}).encode(),'/capacity':json.dumps({'items':[{'url':f'https://example.com/{i}.pkg'} for i in range(200)]}).encode(),'/max':json.dumps({'items':[base]+[{'url':f'https://example.com/{i}.pkg'} for i in range(199)]}).encode(),'/slow':valid}
bodies.update({'/ignored-invalid':b'{"ignored":truuue,"items":[{"url":"https://example.com/a.pkg"}]}','/escaped-nul':b'{"items":[{"url":"https://example.com/\\u0000x"}]}','/name-type':b'{"items":[{"url":"https://example.com/a.pkg","name":123}]}','/utf8':b'{"items":[{"url":"https://example.com/a.pkg","name":"\xff"}]}','/deep':b'{"ignored":'+b'['*70+b'0'+b']'*70+b',"items":[{"url":"https://example.com/a.pkg"}]}'})
requests=[]
class Handler(http.server.BaseHTTPRequestHandler):
 def log_message(self,*args):pass
 def do_GET(self):
  requests.append(self.path)
  if self.path=='/redirect':self.send_response(302);self.send_header('Location','/valid');self.end_headers();return
  if self.path not in bodies:self.send_error(404);return
  body=bodies[self.path];self.send_response(206 if self.path=='/partial' else 200)
  self.send_header('Content-Type','text/html' if self.path=='/html' else 'application/json')
  if self.path!='/unknown':self.send_header('Content-Length',str(len(body)+(100 if self.path=='/truncated' else 0)))
  self.end_headers()
  try:
   if self.path=='/slow':
    import time
    self.wfile.write(body[:5]);self.wfile.flush();time.sleep(.2);self.wfile.write(body[5:])
   else:self.wfile.write(body)
  except (BrokenPipeError,ConnectionResetError):pass
server=http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler);thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start();results=[]
try:
 cases=[('/valid','cancel',1),('/valid','confirm',3),('/valid','stale',2),('/valid','write-fail',1),('/duplicate','confirm',1),('/max','confirm',200),('/redirect','confirm',3),('/slow','cancel-read',1)]+[(p,'error',1) for p in ['/invalid','/empty','/nul','/html','/truncated','/unknown','/large','/partial','/control','/records','/capacity','/missing','/ignored-invalid','/escaped-nul','/name-type','/utf8','/deep']]
 for route,action,count in cases:
  proc=subprocess.run([binary,f'http://127.0.0.1:{server.server_port}{route}',action],capture_output=True,text=True,timeout=20)
  assert proc.returncode==0,(route,action,proc.stdout,proc.stderr)
  r=json.loads(next(line for line in reversed(proc.stdout.splitlines()) if line.startswith('{')));assert r['catalog_after']==count and r['marker_preserved'];results.append({'route':route,'action':action,**r})
 assert not any('.pkg' in r for r in requests)
 print(json.dumps({'passed':True,'cases':len(results),'no_pkg_requests':True,'results':results}))
finally:server.shutdown();server.server_close();thread.join()
