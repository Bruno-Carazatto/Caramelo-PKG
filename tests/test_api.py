#!/usr/bin/env python3
"""Exercise the real server, downloader and file operations on a temporary root."""
import hashlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import subprocess
import tempfile
import threading
import time
from urllib.error import HTTPError
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parent.parent
BASE = "http://127.0.0.1:8130"
DATA = bytes(range(256)) * (32 * 1024)


class FileServer(BaseHTTPRequestHandler):
    def do_GET(self):
        start, end = 0, len(DATA) - 1
        requested = self.headers.get("Range")
        if requested:
            first, last = requested.removeprefix("bytes=").split("-")
            start = int(first)
            end = int(last) if last else end
        self.send_response(206 if requested else 200)
        self.send_header("Content-Type", "application/octet-stream")
        self.send_header("Content-Length", str(end - start + 1))
        self.send_header("ETag", '"api-fixture-v1"')
        if requested:
            self.send_header("Content-Range", f"bytes {start}-{end}/{len(DATA)}")
        self.end_headers()
        try:
            self.wfile.write(DATA[start:end + 1])
        except (BrokenPipeError, ConnectionResetError):
            pass

    def log_message(self, *_):
        pass


def api(method, path, data=None, headers=None):
    req = Request(BASE + path, method=method, headers={"Content-Type": "application/json", **(headers or {})},
                  data=None if data is None else json.dumps(data).encode())
    with urlopen(req, timeout=5) as response:
        return json.load(response)


def wait_for(fn, timeout=15):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        value = fn()
        if value:
            return value
        time.sleep(.05)
    raise AssertionError("Timed out waiting for the expected state")


def expect_error(method, path, data=None, headers=None, status=None):
    try:
        api(method, path, data, headers)
    except HTTPError as error:
        if status:
            assert error.code == status, (error.code, status)
        return
    raise AssertionError("Request unexpectedly accepted")


def main():
    source = ThreadingHTTPServer(("127.0.0.1", 0), FileServer)
    threading.Thread(target=source.serve_forever, daemon=True).start()
    with tempfile.TemporaryDirectory(prefix="ps4dm-api-") as directory:
        with open(Path(directory) / "server.log", "wb") as log:
            binary = Path(os.environ.get("PS4DM_TEST_BINARY", ROOT / "build/host/ps4dm"))
            proc = subprocess.Popen([binary], cwd=ROOT,
                                    env={**os.environ, "PS4DM_HOME": directory}, stdout=log, stderr=log)
            try:
                def ready():
                    assert proc.poll() is None, "Server exited before becoming ready"
                    try:
                        return api("GET", "/api/state")
                    except OSError:
                        return None
                state = wait_for(ready)
                assert state["platform"] == "host"
                assert state["capabilities"] == {"extract": False, "install": False}
                roots = api("GET", "/api/fs/roots")["roots"]
                target = roots[0]["path"]
                assert target == directory + "/downloads"
                assert roots[0]["total"] > 0 and roots[0]["free"] > 0, roots
                assert roots[0]["space_error"] is None, roots
                initial_uptime = state["uptime"]
                wait_for(lambda: api("GET", "/api/state")["uptime"] > initial_uptime, timeout=3)
                expect_error("GET", "/api/state", headers={"Origin": "https://untrusted.example"}, status=403)
                expect_error("GET", "/api/state", headers={"Host": "untrusted.example"}, status=403)
                expect_error("POST", "/api/downloads", {"url": "file:///etc/passwd", "dir": target})
                expect_error("POST", "/api/downloads", {"url": "http://127.0.0.1/file", "dir": "/tmp"})
                expect_error("GET", "/api/fs/list?path=/etc")
                url = f"http://127.0.0.1:{source.server_port}/fixture.bin"
                ident = api("POST", "/api/downloads", {"url": url, "dir": target, "connections": 4})["id"]

                def complete():
                    download = next(d for d in api("GET", "/api/state")["downloads"] if d["id"] == ident)
                    assert download["state"] != "failed", download
                    return download["state"] == "done"
                wait_for(complete)
                output = Path(target) / "fixture.bin"
                assert hashlib.sha256(output.read_bytes()).digest() == hashlib.sha256(DATA).digest()
                api("POST", "/api/fs/rename", {"path": str(output), "name": "renamed.bin"})
                api("POST", "/api/fs/mkdir", {"path": target + "/copy"})
                api("POST", "/api/fs/paste", {"op": "copy", "from": [target + "/renamed.bin"], "to": target + "/copy"})
                wait_for(lambda: api("GET", "/api/state")["job"]["state"] == "done")
                assert (Path(target) / "copy/renamed.bin").read_bytes() == DATA
                api("POST", "/api/fs/delete", {"paths": [target + "/copy"]})
                wait_for(lambda: api("GET", "/api/state")["job"]["state"] == "done")
                assert not (Path(target) / "copy").exists()
                (Path(target) / "escape").symlink_to("/etc", target_is_directory=True)
                expect_error("GET", "/api/fs/list?path=" + target + "/escape")
                expect_error("POST", "/api/fs/delete", {"paths": [target]})
                api("POST", "/api/exit", {})
                assert proc.wait(timeout=10) == 0
                print("test_api: download bytes, filesystem jobs, path confinement, origin checks and shutdown passed")
            finally:
                if proc.poll() is None:
                    proc.terminate()
                    proc.wait(timeout=10)
                source.shutdown()
                source.server_close()


if __name__ == "__main__":
    main()
