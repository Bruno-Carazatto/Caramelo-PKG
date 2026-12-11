#!/usr/bin/env python3
"""Actual HTTP -> retained external descriptor, including namespace disappearance."""
import hashlib
import http.server
import os
from pathlib import Path
import subprocess
import tempfile
import threading
import time
ROOT = Path(__file__).resolve().parent.parent
PAYLOAD = (bytes(range(251)) * ((16 * 1024 * 1024 // 251) + 1))[:16 * 1024 * 1024]
class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args): pass
    def do_GET(self):
        self.send_response(200)
        self.send_header('Content-Type', 'text/html' if self.path == '/page' else 'application/octet-stream')
        if self.path == '/large': self.send_header('Content-Length', str(64 * 1024 * 1024 + 1))
        elif self.path == '/partial': self.send_header('Content-Length', '4096')
        elif self.path == '/slow': self.send_header('Content-Length', str(len(PAYLOAD)))
        elif self.path != '/unknown': self.send_header('Content-Length', str(20 if self.path == '/page' else len(PAYLOAD)))
        self.send_header('Connection', 'close'); self.end_headers()
        try:
            if self.path == '/large': return
            if self.path == '/partial': self.wfile.write(PAYLOAD[:256]); return
            if self.path == '/page': self.wfile.write(b'<html>not a file</html>'); return
            for pos in range(0, len(PAYLOAD), 65536):
                self.wfile.write(PAYLOAD[pos:pos+65536]); self.wfile.flush()
                if self.path == '/slow': time.sleep(.03)
        except (BrokenPipeError, ConnectionResetError): pass
server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
thread = threading.Thread(target=server.serve_forever, daemon=True); thread.start()
try:
    for endpoint, mode in [('/ok','ok'),('/ok','move'),('/unknown','ok'),('/page','fail'),('/large','fail'),('/partial','fail'),('/slow','cancel')]:
        with tempfile.TemporaryDirectory(prefix='caramelo-runtime-http-') as temp:
            parent = Path(temp)/'external'; parent.mkdir(mode=0o700)
            result = subprocess.run([os.environ.get('PS4DM_RUNTIME_BINARY', str(ROOT/'build/host/test_drive_runtime')), str(parent), f'http://127.0.0.1:{server.server_port}{endpoint}', str(len(PAYLOAD)), mode], capture_output=True, text=True, timeout=30)
            assert result.returncode == 0, (endpoint,mode,result.stdout,result.stderr)
            actual = Path(str(parent)+'.moved') if mode=='move' else parent
            files = list(actual.glob('caramelo-download-runtime-*.bin')); assert len(files)==1, files
            reservations=list(actual.glob('caramelo-queue-*.bin')); assert len(reservations)==8 and all(f.stat().st_size==0 for f in reservations)
            if mode in ('ok','move'):
                assert hashlib.sha256(files[0].read_bytes()).digest()==hashlib.sha256(PAYLOAD).digest()
            if mode=='move': assert list(parent.iterdir())==[]
    print('test_drive_runtime: real HTTP, exported reads, SHA256, vanished namespace, strict limits, HTML/truncation rejection and cancellation passed')
finally:
    server.shutdown(); server.server_close(); thread.join()
