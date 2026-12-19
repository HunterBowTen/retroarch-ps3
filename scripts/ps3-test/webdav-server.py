#!/usr/bin/env python3
"""A small WebDAV server for testing RetroRSX's Cloud Sync. No login, no TLS: test networks only.

    scripts/ps3-test/webdav-server.py DIR [PORT]

Serves DIR (created if missing) on every interface, port 8099 by default, and prints each request.
In RetroRSX: Settings, Saving, Cloud Sync, with the URL http://<this Mac>:8099/ and any user name.
"""
import os
import shutil
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import quote, unquote, urlparse
from xml.sax.saxutils import escape

ROOT = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else sys.exit(__doc__)
PORT = int(sys.argv[2]) if len(sys.argv) > 2 else 8099


class Dav(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def local(self, url=None):
        path = os.path.normpath(os.path.join(ROOT, unquote(urlparse(url or self.path).path).lstrip("/")))
        if path != ROOT and not path.startswith(ROOT + os.sep):
            raise PermissionError(path)
        return path

    def reply(self, code, body=b"", ctype="text/plain", extra=()):
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        for k, v in extra:
            self.send_header(k, v)
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(body)

    def body(self):
        if self.headers.get("Transfer-Encoding", "").lower() == "chunked":
            data = b""
            while True:
                size = int(self.rfile.readline().split(b";")[0], 16)
                if size == 0:
                    self.rfile.readline()
                    return data
                data += self.rfile.read(size)
                self.rfile.readline()
        return self.rfile.read(int(self.headers.get("Content-Length") or 0))

    def do_OPTIONS(self):
        self.body()
        self.reply(200, extra=(("DAV", "1"), ("Allow", "OPTIONS, GET, HEAD, PUT, DELETE, MKCOL, PROPFIND, MOVE, COPY")))

    def do_PROPFIND(self):
        self.body()
        path = self.local()
        if not os.path.exists(path):
            return self.reply(404)
        items = [path]
        if os.path.isdir(path) and self.headers.get("Depth", "1") != "0":
            items += [os.path.join(path, n) for n in sorted(os.listdir(path))]
        out = ['<?xml version="1.0" encoding="utf-8"?><D:multistatus xmlns:D="DAV:">']
        for item in items:
            href = "/" + quote(os.path.relpath(item, ROOT).replace(os.sep, "/")) if item != ROOT else "/"
            if os.path.isdir(item):
                href = href.rstrip("/") + "/"
                kind, size = "<D:resourcetype><D:collection/></D:resourcetype>", ""
            else:
                kind = "<D:resourcetype/>"
                size = f"<D:getcontentlength>{os.path.getsize(item)}</D:getcontentlength>"
            out.append(f"<D:response><D:href>{escape(href)}</D:href><D:propstat><D:prop>{kind}{size}"
                       "</D:prop><D:status>HTTP/1.1 200 OK</D:status></D:propstat></D:response>")
        out.append("</D:multistatus>")
        self.reply(207, "".join(out).encode(), 'application/xml; charset="utf-8"')

    def do_MKCOL(self):
        self.body()
        path = self.local()
        if os.path.exists(path):
            return self.reply(405)
        if not os.path.isdir(os.path.dirname(path)):
            return self.reply(409)
        os.mkdir(path)
        self.reply(201)

    def do_PUT(self):
        data = self.body()
        path = self.local()
        if not os.path.isdir(os.path.dirname(path)):
            return self.reply(409)
        new = not os.path.exists(path)
        with open(path, "wb") as f:
            f.write(data)
        self.reply(201 if new else 204)

    def do_GET(self):
        path = self.local()
        if not os.path.isfile(path):
            return self.reply(404)
        with open(path, "rb") as f:
            self.reply(200, f.read(), "application/octet-stream")

    do_HEAD = do_GET

    def do_DELETE(self):
        self.body()
        path = self.local()
        if not os.path.exists(path):
            return self.reply(404)
        shutil.rmtree(path) if os.path.isdir(path) else os.remove(path)
        self.reply(204)

    def do_MOVE(self):
        self.body()
        src, dst = self.local(), self.local(self.headers.get("Destination", ""))
        if not os.path.exists(src):
            return self.reply(404)
        new = not os.path.exists(dst)
        os.replace(src, dst)
        self.reply(201 if new else 204)

    def do_COPY(self):
        self.body()
        src, dst = self.local(), self.local(self.headers.get("Destination", ""))
        if not os.path.isfile(src):
            return self.reply(404)
        if not os.path.isdir(os.path.dirname(dst)):
            return self.reply(409)
        new = not os.path.exists(dst)
        shutil.copyfile(src, dst)
        self.reply(201 if new else 204)

    def log_message(self, fmt, *args):
        print(self.command, unquote(self.path), "->", args[1] if len(args) > 1 else "", flush=True)


os.makedirs(ROOT, exist_ok=True)
print(f"WebDAV: {ROOT} on port {PORT}", flush=True)
ThreadingHTTPServer(("0.0.0.0", PORT), Dav).serve_forever()
