#!/usr/bin/env python3
"""test_update_server.py <file> <port>: answers the in-game update's tests (tools/test_update.cpp, and the
PC test build with TBRB_TEST_UPDATE_URL) as GitHub's servers would: a list of releases, the locked .nro
whole with its size or in chunks, through a redirect, and a 404.

  /releases.json          a list of releases with the file as Pepperland-NX-9.9.9.nro.locked
  /download/...           the file, through a redirect to /sized (as github.com sends to its file store)
  /sized, /chunked        the file, with Content-Length or chunked
  /missing                404
SLOW=1 in the environment sends the file slowly (about 25 s), to see the download's progress.
"""
import http.server
import json
import os
import sys
import time

DATA = open(sys.argv[1], "rb").read()
PORT = int(sys.argv[2])


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *args):
        pass

    def send(self, code, headers, body=b""):
        self.send_response(code)
        for k, v in headers:
            self.send_header(k, v)
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        p = self.path
        if p.startswith("/releases.json"):
            base = "http://127.0.0.1:%d/download/v%%s/Pepperland-NX-%%s.nro.locked" % PORT
            body = json.dumps([
                {"tag_name": "v1.0.0", "assets": [{"name": "Pepperland-NX-1.0.0.nro.locked", "size": 5,
                                                    "browser_download_url": base % ("1.0.0", "1.0.0")}]},
                {"tag_name": "v9.9.9", "assets": [
                    {"name": "Pepperland-NX-9.9.9-source.zip", "size": 7,
                     "browser_download_url": base.replace(".nro.locked", "-source.zip") % ("9.9.9", "9.9.9")},
                    {"name": "Pepperland-NX-9.9.9.nro.locked", "size": len(DATA),
                     "browser_download_url": base % ("9.9.9", "9.9.9")}]},
            ]).encode()
            self.send(200, [("Content-Type", "application/json"), ("Content-Length", str(len(body)))], body)
        elif p.startswith("/download/"):
            self.send(302, [("Location", "/sized"), ("Content-Length", "0")])
        elif p == "/sized":
            if os.environ.get("SLOW"):
                self.send(200, [("Content-Length", str(len(DATA)))])
                for at in range(0, len(DATA), 65536):
                    self.wfile.write(DATA[at:at + 65536])
                    time.sleep(0.075)
            else:
                self.send(200, [("Content-Length", str(len(DATA)))], DATA)
        elif p == "/chunked":
            self.send_response(200)
            self.send_header("Transfer-Encoding", "chunked")
            self.end_headers()
            at, size = 0, 1
            while at < len(DATA):
                part = DATA[at:at + size]
                self.wfile.write(b"%x\r\n" % len(part) + part + b"\r\n")
                at += len(part)
                size = size * 3 + 7 if size < 70000 else 1000
            self.wfile.write(b"0\r\n\r\n")
        else:
            self.send(404, [("Content-Length", "0")])


http.server.ThreadingHTTPServer(("127.0.0.1", PORT), Handler).serve_forever()
