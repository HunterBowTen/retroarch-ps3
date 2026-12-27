#!/usr/bin/env python3
"""A ps3netsrv that is slow, broken or hostile on purpose, for scripts/net-share-test.sh.

    fake_server.py MODE PORT

It speaks the server's protocol (16-byte requests, big-endian) and keeps its rules: one connection per client
address (a new one closes the older), one active file per connection. A file's content is a pattern of its
path and the offset (pattern() below, and the same in ns_tests.c), so data from the wrong file or the wrong
place shows. Every file is 1 GiB unless its name says otherwise: "/small.cue" is 4096 bytes, "/missing" and
anything below it does not exist, "/dir" and "/" are folders.

MODE "ok" answers properly. The others break one thing each; the names match the tests.
"""
import socket
import struct
import sys
import threading
import time

mode, port = sys.argv[1], int(sys.argv[2])
OPEN_FILE, READ_FILE, OPEN_DIR, READ_ENTRY_V2, STAT_FILE, READ_DIR = 0x1224, 0x1227, 0x122A, 0x122F, 0x1230, 0x1232
lock = threading.Lock()
reads = 0          # READ_FILE requests so far, on all connections
last = None        # the one connection this client address has


def fnv(path):
    h = 0x811C9DC5
    for b in path:
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return h


def pattern(path, offset, n):
    """Every 8 bytes: the path's hash and the offset's number, big-endian."""
    seed, first = fnv(path) << 32, offset & ~7
    data = b"".join(struct.pack(">Q", seed | ((first + i) // 8 & 0xFFFFFFFF)) for i in range(0, n + 16, 8))
    return data[offset - first:offset - first + n]


def size_of(path):
    if path == b"/missing" or path.startswith(b"/missing/"):
        return None
    if path in (b"/", b"/dir"):
        return 0
    return 4096 if path.endswith(b".cue") else 1 << 30


def recv_all(c, n):
    data = b""
    while len(data) < n:
        part = c.recv(n - len(data))
        if not part:
            raise EOFError
        data += part
    return data


def record(name, size=1, is_dir=0):
    return struct.pack(">qQb", size, 1, is_dir) + name.ljust(512, b"\0")[:512]


def serve(c):
    global reads
    c.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    active, entries = None, 0
    try:
        while True:
            head = recv_all(c, 16)
            op, plen = struct.unpack(">HH", head[:4])
            path = recv_all(c, plen) if op in (OPEN_FILE, OPEN_DIR, STAT_FILE) else b""
            if mode == "mute":
                continue
            if op == OPEN_FILE:
                size = size_of(path)
                if mode == "closeopen":
                    c.close()
                    return
                if mode == "hugesize":
                    size = 2 ** 63 - 1
                if mode == "negsize":
                    size = -5
                if size is None or path in (b"/", b"/dir"):
                    c.sendall(struct.pack(">qQ", -1, 0))
                    c.close()          # as the real server: a failed open ends the connection
                    return
                active = path
                c.sendall(struct.pack(">qQ", size, 1))
            elif op == STAT_FILE:
                size = size_of(path)
                reply = struct.pack(">qQQQb", -1 if size is None else size, 1, 1, 1, path in (b"/", b"/dir"))
                if mode == "statneg":
                    reply = struct.pack(">qQQQb", -5, 1, 1, 1, 0)
                c.sendall(reply[:20] if mode == "shortstat" else reply)
            elif op == READ_FILE:
                n, offset = struct.unpack(">IQ", head[4:16])
                with lock:
                    reads += 1
                    nth = reads
                if active is None:
                    c.sendall(struct.pack(">i", -1))
                    continue
                data = pattern(active, offset, n)
                if mode == "slow":
                    time.sleep(0.05)   # a slow network: 64 KiB take this long
                if mode == "stale" and nth == 2:
                    time.sleep(2.5)   # one hiccup, longer than the test's 1 s timeout; then the reply, late
                if mode == "toomany":
                    c.sendall(struct.pack(">i", n + 100) + pattern(active, offset, n + 100))
                elif mode == "neg":
                    c.sendall(struct.pack(">i", -1))
                elif mode == "min":
                    c.sendall(struct.pack(">i", -2 ** 31))
                elif mode == "zero":
                    c.sendall(struct.pack(">i", 0))
                elif mode == "half":
                    c.sendall(struct.pack(">i", n) + data[:n // 2])
                    c.close()
                    return
                elif mode == "drip":
                    c.sendall(struct.pack(">i", n))
                    for b in data:
                        c.sendall(bytes([b]))
                        time.sleep(0.2)
                else:
                    c.sendall(struct.pack(">i", n) + data)
            elif op == OPEN_DIR:
                entries = 0
                missing = size_of(path) is None
                c.sendall(struct.pack(">i", -7 if mode == "dirneg" else -1 if missing else 0))
            elif op == READ_DIR:
                if mode == "dircount":
                    c.sendall(struct.pack(">q", 1 << 40))
                elif mode == "dirhalf":
                    c.sendall(struct.pack(">q", 100) + b"".join(record(b"f%d" % i) for i in range(10)))
                    c.close()
                    return
                elif mode == "dirdrip":
                    c.sendall(struct.pack(">q", 400))
                    for i in range(400):
                        c.sendall(record(b"f%d" % i))
                        time.sleep(0.2)
                elif mode == "dirnames":
                    recs = [record(b"ok1"), record(b""), record(b"../../dev_hdd0/x"), record(b"a/b"), record(b"."),
                            record(b".."), record(b"N" * 512), record(b"L" * 300), record(b"minus", -5),
                            record(b"huge", 2 ** 62), record(b"ok2"), record(b"sub", 0, 1)]
                    c.sendall(struct.pack(">q", len(recs)) + b"".join(recs))
                elif mode in ("v2endless", "v2long", "v2names", "v2stop"):
                    c.sendall(struct.pack(">q", 4096) + b"".join(record(b"r%04d" % i) for i in range(4096)))
                else:
                    recs = [record(b"ROMS", 0, 1), record(b"psxiso", 0, 1), record(b"small.cue", 4096), record(b"big.bin", 1 << 30)]
                    c.sendall(struct.pack(">q", len(recs)) + b"".join(recs))
            elif op == READ_ENTRY_V2:
                entries += 1
                name = b"v%06d" % entries
                if mode == "v2long":
                    name = b"A" * 65535
                elif mode == "v2names":
                    name = [b"good1", b"", b"a\0b", b"../x", b"s/l", b"good2"][entries - 1] if entries <= 6 else None
                elif mode == "v2stop":
                    name = None if entries > 3 else name
                elif mode != "v2endless":
                    name = None
                if name is None:
                    c.sendall(struct.pack(">qQQQHb", -1, 0, 0, 0, 0, 0))
                else:
                    c.sendall(struct.pack(">qQQQHb", 1, 1, 1, 1, len(name), 0) + name)
            else:
                return
    except (EOFError, OSError):
        pass
    finally:
        try:
            c.close()
        except OSError:
            pass


s = socket.socket()
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(("127.0.0.1", port))
if mode == "off":
    # A full accept queue: further SYNs are dropped, as by a computer that is switched off
    s.listen(0)
    keep = []
    for _ in range(4):
        k = socket.socket()
        k.setblocking(False)
        k.connect_ex(("127.0.0.1", port))
        keep.append(k)
    print("ready", flush=True)
    time.sleep(100000)
s.listen(50)
print("ready", flush=True)
while True:
    conn, _ = s.accept()
    with lock:
        if last is not None:
            try:
                last.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
        last = conn
    threading.Thread(target=serve, args=(conn,), daemon=True).start()
