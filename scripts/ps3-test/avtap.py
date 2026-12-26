#!/usr/bin/env python3
"""avtap.py: records and measures the sound and video of a running RetroRSX debug build (AVTAP=1).

  avtap.py record OUT [--secs 30] [--size 256x144] [--every 4] [--burst N] [--live] [--host IP]
  avtap.py report OUT      measures OUT/capture.rtap; writes report.json, sound.wav, video.mp4, flagged pictures
  avtap.py selftest        a pretend console with known faults: the report must find each one

record needs only Python; report needs numpy and ffmpeg. See docs/internal/live-av.md.
"""
import argparse, json, os, random, shutil, socket, struct, subprocess, sys, tempfile, threading, time
from pathlib import Path

PORT = 55356
HEAD = struct.Struct(">4sBBHIQII")
RATE = 48000
SETTLE = 1_000_000  # us left out of a report: setting up the picture memory makes the game hitch once
BLOCK = 256


def host_default():
    if os.environ.get("PS3_HOST"):
        return os.environ["PS3_HOST"]
    try:
        for line in (Path.home() / ".config/ps3-run/hosts").read_text().splitlines():
            if line.startswith("PS3_HOST="):
                return line.split("=", 1)[1].strip().strip('"')
    except OSError:
        pass
    sys.exit("no console address: use --host or PS3_HOST")


# ---- record ----

def player(args):
    if not shutil.which("ffplay"):
        sys.exit("--live needs ffplay (ffmpeg)")
    return subprocess.Popen(["ffplay", "-loglevel", "error", "-fflags", "nobuffer", "-probesize", "32", *args, "-i", "-"],
                            stdin=subprocess.PIPE)


def record(out, host, secs, width, height, every, burst, pool, live, port=PORT):
    out.mkdir(parents=True, exist_ok=True)
    session = random.randrange(1, 1 << 31)
    ask = f"RTAP1 {session} 1 {width} {height} {every} {burst} {pool}".encode()
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4 << 20)
    s.settimeout(0.2)
    sound = player(["-nodisp", "-f", "s16be", "-ar", str(RATE), "-ch_layout", "stereo"]) if live else None
    picture = player(["-f", "rawvideo", "-pixel_format", "rgb565be", "-video_size", f"{width}x{height}",
                      "-framerate", "60"]) if live and width else None
    begin = asked = shown = 0.0
    start = time.monotonic()
    count = {}
    under = 0
    parts = {}
    with open(out / "capture.rtap", "wb") as f:
        f.write(b"RTAPFILE" + struct.pack(">HHHH", width, height, every, burst))
        while True:
            now = time.monotonic()
            if now - asked >= 1:
                asked = now
                s.sendto(ask, (host, port))
            if not begin and now - start > 8:
                sys.exit(f"no answer from {host}:{port}: is an AVTAP=1 build running there, with the network up?")
            if begin and now - begin >= secs:
                break
            try:
                data = s.recv(2048)
            except socket.timeout:
                continue
            if len(data) < HEAD.size or data[:4] != b"RTAP":
                continue
            magic, kind, version, size, sess, stamp, number, _ = HEAD.unpack_from(data)
            if sess != session or size != len(data) - HEAD.size:
                continue
            begin = begin or now
            f.write(struct.pack(">H", len(data)) + data)
            kind = chr(kind)
            count[kind] = count.get(kind, 0) + 1
            body = data[HEAD.size:]
            if kind == "A":
                under += struct.unpack_from(">H", body)[0]
                if sound:
                    try:
                        sound.stdin.write(body[12:]); sound.stdin.flush()
                    except OSError:
                        sound = None
            elif kind == "V" and picture:
                chunks = struct.unpack_from(">H", body, 6)[0]
                got = parts.setdefault(number, {})
                got[struct.unpack_from(">H", body, 4)[0]] = body[12:]
                if len(got) == chunks:
                    try:
                        picture.stdin.write(b"".join(got[i] for i in range(chunks))); picture.stdin.flush()
                    except OSError:
                        picture = None
                    parts = {k: v for k, v in parts.items() if k > number}
            if now - shown >= 1:
                shown = now
                print(f"\r{now - begin:5.0f} s  sound blocks {count.get('A', 0)}  empty {under}  "
                      f"picture packets {count.get('V', 0)}  ", end="", file=sys.stderr, flush=True)
    print(file=sys.stderr)
    for p in (sound, picture):
        if p:
            p.terminate()
    print(out / "capture.rtap")


# ---- report ----

def load(path):
    data = Path(path).read_bytes()
    if data[:8] != b"RTAPFILE":
        sys.exit(f"{path}: not a capture")
    cap = {"set": struct.unpack_from(">HHHH", data, 8), "audio": {}, "flips": {}, "calls": {}, "pictures": {},
           "status": []}
    at = 16
    while at + 2 <= len(data):
        size = struct.unpack_from(">H", data, at)[0]
        p = data[at + 2:at + 2 + size]
        at += 2 + size
        if len(p) != size:
            break
        _, kind, _, _, _, stamp, number, _ = HEAD.unpack_from(p)
        body = p[HEAD.size:]
        kind = chr(kind)
        if kind == "A":
            under, channels, frames, _, clipped = struct.unpack_from(">HHHHI", body)
            cap["audio"][number] = (stamp, under, clipped, body[12:12 + frames * 4])
        elif kind in "FC":
            into = cap["flips" if kind == "F" else "calls"]
            for i in range(struct.unpack_from(">H", body)[0]):
                t, n, fresh = struct.unpack_from(">QII", body, 4 + 16 * i)
                into[n] = (t, fresh)
        elif kind == "V":
            w, h, chunk, chunks, offset = struct.unpack_from(">HHHHI", body)
            pic = cap["pictures"].setdefault(number, {"time": stamp, "w": w, "h": h, "chunks": chunks, "got": {}})
            pic["got"][chunk] = body[12:]
        elif kind == "S":
            cap["status"].append((stamp,) + struct.unpack_from(">8I", body))
    return cap


def runs(flags):
    """[start, end) of each run of true values"""
    import numpy as np
    edge = np.diff(np.concatenate(([0], np.asarray(flags, dtype=np.int8), [0])))
    return list(zip(np.flatnonzero(edge == 1).tolist(), np.flatnonzero(edge == -1).tolist()))


def measure_sound(cap, t0, out):
    import numpy as np, wave
    blocks = cap["audio"]
    if not blocks:
        return {"error": "no sound blocks: the audio driver isn't running"}, None
    first, last = min(blocks), max(blocks)
    n = last - first + 1
    pcm = np.zeros((n * BLOCK, 2), dtype=np.int16)
    have = np.zeros(n, bool)
    empty = np.zeros(n, bool)
    clipped = 0
    stamp = np.zeros(n)
    for number, (t, under, clip, data) in blocks.items():
        i = number - first
        have[i], empty[i], stamp[i] = True, bool(under), t
        clipped += clip
        a = np.frombuffer(data, dtype=">i2").reshape(-1, 2)
        pcm[i * BLOCK:i * BLOCK + len(a)] = a
    start = min(t for t, *_ in blocks.values())
    sec = lambda i: round((start - t0) / 1e6 + i * BLOCK / RATE, 3)

    # An empty block in the middle of sound is heard as a dropout; half a second or more is sound that stopped.
    drop, stopped = [], []
    for a, b in runs(empty):
        entry = {"at": sec(a), "ms": round((b - a) * BLOCK * 1000 / RATE, 1)}
        (stopped if (b - a) * BLOCK / RATE >= 0.5 or a == 0 or b == n else drop).append(entry)

    # Clicks: a bend in the wave far sharper than all others within 50 ms on either side. Blocks around a
    # dropout or a network loss don't count again.
    x = pcm.astype(np.float64).mean(axis=1) / 32768
    bend = np.zeros(len(x))
    if len(x) > 2:
        bend[1:-1] = np.abs(x[2:] - 2 * x[1:-1] + x[:-2])
    bad = np.repeat(~have | empty, BLOCK)
    for a, b in runs(bad):
        bend[max(0, a - 4):b + 4] = 0
    size, near = RATE // 1000, 50
    ms = len(bend) // size
    top = bend[:ms * size].reshape(ms, size).max(axis=1) if ms else np.zeros(0)
    clicks = []
    for i in np.flatnonzero(top > 0.05):
        around = np.concatenate((top[max(0, i - near):max(0, i - 1)], top[i + 2:i + near + 1]))
        if len(around) and top[i] > 4 * around.max() and (not clicks or i - clicks[-1] > 3):
            clicks.append(int(i))

    gaps = np.diff(stamp[have]) / np.maximum(1, np.diff(np.flatnonzero(have))) / (BLOCK * 1e6 / RATE)
    level = lambda v: round(20 * float(np.log10(max(v, 1e-6))), 1)
    with wave.open(str(out / "sound.wav"), "wb") as w:
        w.setnchannels(2); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes(pcm.astype("<i2").tobytes())
    return {
        "seconds": round(n * BLOCK / RATE, 1),
        "dropouts": len(drop), "dropout_ms": round(sum(d["ms"] for d in drop), 1), "dropout_list": drop[:50],
        "stopped": stopped[:20],
        "possible_clicks": len(clicks), "click_list": [round((start - t0) / 1e6 + c / 1000, 3) for c in clicks[:50]],
        "clipped_samples": clipped,
        "peak_db": level(np.abs(x).max()), "rms_db": level(float(np.sqrt((x ** 2).mean()))),
        # The port holds 8 blocks; a thread more than 7 blocks late has let it repeat old sound.
        "late_wakeups": int((gaps > 7).sum()), "worst_wakeup_blocks": round(float(gaps.max()), 1) if len(gaps) else 0,
        "lost_on_network": int((~have).sum()),
    }, start


def measure_motion(cap, t0):
    import numpy as np
    def series(d):
        k = sorted(d)
        return np.array(k), np.array([d[i][0] for i in k], dtype=np.float64), np.array([d[i][1] for i in k])
    res = {}
    if len(cap["flips"]) < 10:
        return {"error": "no flips"}
    num, t, _ = series(cap["flips"])
    step = np.diff(t)[np.diff(num) == 1]
    # The refresh rate from the usual step: 1, 2 or 3 refreshes for a game at full, half or a third of the speed
    usual = float(np.median(step))
    hz = min((abs(usual - k * 1e6 / hz) + (k - 1) * 100, hz) for hz in (59.94, 50.0) for k in (1, 2, 3))[1]
    v = np.maximum(1, np.round(step * hz / 1e6)).astype(int)
    at = (t[:-1][np.diff(num) == 1] - t0) / 1e6
    whole = np.floor((t - t[0]) / 1e6).astype(int)
    per = np.bincount(whole)[:-1] if whole[-1] else np.array([len(t)])
    worst = np.argsort(-step)[:10]
    res["screen_hz"] = hz
    res["flips_per_second"] = round((num[-1] - num[0]) * 1e6 / (t[-1] - t[0]), 2)
    res["worst_second"] = int(per.min())
    res["on_screen_for"] = {f"{k} refresh{'es' if k > 1 else ''}": int((v == k).sum()) for k in sorted(set(v.tolist()))}
    res["late_frames_percent"] = round(float((v > 1).mean()) * 100, 2)
    res["longest_ms"] = round(float(step.max()) / 1000, 1)
    res["worst"] = [{"at": round(float(at[i]), 3), "ms": round(float(step[i]) / 1000, 1)} for i in worst if v[i] > 1]
    if len(cap["calls"]) > 10:
        num, t, fresh = series(cap["calls"])
        rate = (num[-1] - num[0]) * 1e6 / (t[-1] - t[0])
        res["frame_calls_per_second"] = round(rate, 2)
        res["new_pictures_per_second"] = round(rate * float(fresh.mean()), 2)
    return res


def measure_picture(cap, t0, out):
    import numpy as np
    pics = []
    lost = 0
    for number in sorted(cap["pictures"]):
        p = cap["pictures"][number]
        raw = b"".join(p["got"].get(i, b"") for i in range(p["chunks"]))
        if len(p["got"]) != p["chunks"] or len(raw) != p["w"] * p["h"] * 2:
            lost += 1
            continue
        a = np.frombuffer(raw, dtype=">u2").reshape(p["h"], p["w"])
        rgb = np.stack(((a >> 11) * 255 // 31, ((a >> 5) & 63) * 255 // 63, (a & 31) * 255 // 31), axis=2).astype(np.uint8)
        pics.append((number, p["time"], rgb))
    if not pics:
        return {"pictures": 0, "incomplete": lost}, pics
    grey = [p[2].astype(np.float32).mean(axis=2) for p in pics]
    diff = np.array([np.abs(b - a).mean() for a, b in zip(grey, grey[1:])])
    flashes = []
    for i in range(1, len(grey) - 1):
        if pics[i + 1][0] - pics[i - 1][0] != 2:
            continue
        around = float(np.abs(grey[i + 1] - grey[i - 1]).mean())
        # Regions, so a small broken texture counts as much as a broken screen
        h, w = grey[i].shape
        cut = lambda a: a[:h // 12 * 12, :w // 16 * 16].reshape(12, h // 12, 16, w // 16).mean(axis=(1, 3))
        one = np.minimum(np.abs(cut(grey[i] - grey[i - 1])), np.abs(cut(grey[i] - grey[i + 1])))
        two = np.abs(cut(grey[i + 1] - grey[i - 1]))
        if one.max() > 24 and (one > 24).sum() > 4 * (two > 12).sum() and around < 12:
            flashes.append(i)
    still = [(a, b) for a, b in runs(diff == 0) if (pics[b][1] - pics[a][1]) > 250000]
    flagged = out / "flagged"
    if flashes:
        flagged.mkdir(exist_ok=True)
        for i in flashes[:12]:
            save_png(flagged / f"flash-{(pics[i][1] - t0) / 1e6:07.3f}s.png",
                     np.concatenate([pics[j][2] for j in (i - 1, i, i + 1)], axis=1))
    return {
        "pictures": len(pics), "incomplete": lost, "size": f"{pics[0][2].shape[1]}x{pics[0][2].shape[0]}",
        "consecutive_drawn": cap["set"][2] == 1 or cap["set"][3] > 0,
        "black_percent": round(100 * sum(float(g.max()) < 8 for g in grey) / len(grey), 1),
        "one_picture_flashes": len(flashes), "flash_list": [round((pics[i][1] - t0) / 1e6, 3) for i in flashes[:50]],
        "unchanged": [{"at": round((pics[a][1] - t0) / 1e6, 3), "ms": round((pics[b][1] - pics[a][1]) / 1000)}
                   for a, b in still[:20]],
    }, pics


def ffmpeg(args, data):
    r = subprocess.run(["ffmpeg", "-y", "-loglevel", "error", *map(str, args)], input=data, capture_output=True)
    if r.returncode:
        print(r.stderr.decode(errors="replace").strip(), file=sys.stderr)


def save_png(path, rgb):
    h, w, _ = rgb.shape
    ffmpeg(["-f", "rawvideo", "-pixel_format", "rgb24", "-video_size", f"{w}x{h}", "-i", "-", "-frames:v", "1", path],
           rgb.tobytes())


def save_video(pics, sound_start, out):
    """60 frames a second in the console's own time: each picture stays until the next one"""
    first, last = pics[0][1], pics[-1][1]
    h, w, _ = pics[0][2].shape
    frames, i = [], 0
    for k in range(int((last - first) * 60 / 1e6) + 1):
        while i + 1 < len(pics) and pics[i + 1][1] <= first + k * 1e6 / 60:
            i += 1
        frames.append(pics[i][2].tobytes())
    args = ["-f", "rawvideo", "-pixel_format", "rgb24", "-video_size", f"{w}x{h}", "-framerate", "60", "-i", "-"]
    if sound_start is not None:
        args += ["-itsoffset", f"{(sound_start - first) / 1e6:.6f}", "-i", out / "sound.wav", "-c:a", "aac", "-shortest"]
    args += ["-vf", "scale=iw*3:ih*3:flags=neighbor", "-c:v", "libx264", "-crf", "18", "-pix_fmt", "yuv420p", out / "video.mp4"]
    ffmpeg(args, b"".join(frames))


def report(out, quiet=False, settle=SETTLE):
    cap = load(out / "capture.rtap")
    times = [a[0] for a in cap["audio"].values()] + [f[0] for f in cap["flips"].values()] + \
            [p["time"] for p in cap["pictures"].values()]
    if not times:
        sys.exit("the capture is empty")
    t0 = min(times) + settle
    for kind in ("audio", "flips", "calls"):
        cap[kind] = {n: v for n, v in cap[kind].items() if v[0] >= t0}
    if cap["set"][3]:  # a burst is taken at once
        t0 -= settle
    cap["pictures"] = {n: v for n, v in cap["pictures"].items() if v["time"] >= t0}
    sound, sound_start = measure_sound(cap, t0, out)
    motion = measure_motion(cap, t0)
    picture, pics = measure_picture(cap, t0, out)
    if pics:
        save_video(pics, sound_start, out)
    tap = {}
    if cap["status"]:
        a, b = cap["status"][0], cap["status"][-1]
        slots = b[8]
        tap = {"screen": f"{b[7] >> 16}x{b[7] & 0xffff}", "sound_blocks_not_sent": b[3] - a[3],
               "events_not_sent": b[4] - a[4], "pictures_skipped": b[5] - a[5], "send_errors": b[6] - a[6],
               "picture_memory": "none" if slots == 0xffffffff else f"{slots} pictures"}
    res = {"sound": sound, "motion": motion, "picture": picture, "tap": tap}
    (out / "report.json").write_text(json.dumps(res, indent=2) + "\n")
    if not quiet:
        for part, values in res.items():
            print(part)
            for k, v in values.items():
                if isinstance(v, list):
                    v = f"{v[:6]}{' ...' if len(v) > 6 else ''}"
                print(f"  {k:24} {v}")
        print(out / "report.json")
    return res


# ---- selftest ----

def pretend_console(sock, stop, seconds):
    """Speaks the console's side with known faults, three times as fast as real time"""
    import numpy as np
    data, who = sock.recvfrom(200)
    _, session, _, w, h, every, burst, _ = data.decode().split()
    session, w, h = int(session), int(w), int(h)
    base = 5_000_000_000

    def send(kind, stamp, number, body):
        sock.sendto(HEAD.pack(b"RTAP", ord(kind), 1, len(body), session, int(stamp), number, 0) + body, who)

    items = []
    t = np.arange(int(seconds * RATE) // BLOCK * BLOCK) / RATE
    wave_ = 0.4 * np.sin(2 * np.pi * 440 * t)
    wave_[int(2.5 * RATE)] += 0.5                               # one click at 2.5 s
    for n in range(len(t) // BLOCK):
        if 700 <= n < 705:                                      # five blocks lost on the network
            continue
        under = n in (200, 201, 400)                            # dropouts of 2 blocks and 1 block
        s = np.zeros(BLOCK) if under else wave_[n * BLOCK:(n + 1) * BLOCK]
        pcm = np.repeat((s * 32767).astype(">i2"), 2).tobytes()
        clip = 7 if n == 50 else 0
        items.append((n * BLOCK / RATE, "A", n, struct.pack(">HHHHI", under, 2, BLOCK, 0, clip) + pcm))
    when, n = 0.0, 0
    flips, calls = [], []
    while when < seconds:
        flips.append((when, n, 1)); calls.append((when, n, n % 2 == 0))  # the core draws every second frame
        shade = 40 + n % 40
        if 120 <= n < 150:                                      # half a second frozen
            shade = 99
        pic = np.full((h, w), (shade >> 3) << 11 | (shade >> 2) << 5 | shade >> 3, dtype=np.uint16)
        pic[:, n * 2 % w] = 0xffff if not 120 <= n < 150 else pic[0, 0]
        if n == 210:                                            # one broken region in one picture
            pic[20:60, 40:90] = 0x07E0
        raw = pic.astype(">u2").tobytes()
        parts = [raw[i:i + 1400] for i in range(0, len(raw), 1400)]
        for i, part in enumerate(parts):
            items.append((when, "V", n, struct.pack(">HHHHI", w, h, i, len(parts), i * 1400) + part))
        when += (3 if n == 90 else 2 if n in (30, 60) else 1) / 59.94   # three late frames
        n += 1
    for kind, ev in (("F", flips), ("C", calls)):
        for i in range(0, len(ev), 60):
            part = ev[i:i + 60]
            items.append((part[-1][0], kind, 0, struct.pack(">HH", len(part), 0) +
                          b"".join(struct.pack(">QII", int(base + a * 1e6), b, c) for a, b, c in part)))
    begin = time.monotonic()
    for at, kind, number, body in sorted(items, key=lambda i: i[0]):
        while (time.monotonic() - begin) * 3 < at:
            time.sleep(0.0005)
        if stop.is_set():
            return
        send(kind, base + at * 1e6, number, body)


def selftest():
    seconds = 6
    srv = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    srv.bind(("127.0.0.1", 0))
    stop = threading.Event()
    threading.Thread(target=pretend_console, args=(srv, stop, seconds), daemon=True).start()
    with tempfile.TemporaryDirectory() as d:
        out = Path(d)
        record(out, "127.0.0.1", seconds / 3 + 1, 128, 72, 1, 0, 4, False, srv.getsockname()[1])
        stop.set()
        r = report(out, quiet=True, settle=0)
        s, m, p = r["sound"], r["motion"], r["picture"]
        checks = [
            ("2 dropouts, 16 ms", s["dropouts"] == 2 and abs(s["dropout_ms"] - 16) < 0.2, (s["dropouts"], s["dropout_ms"])),
            ("1 click at 2.5 s", len(s["click_list"]) == 1 and abs(s["click_list"][0] - 2.5) < 0.01, s["click_list"]),
            ("7 clipped samples", s["clipped_samples"] == 7, s["clipped_samples"]),
            ("5 blocks lost on the network, not dropouts", s["lost_on_network"] == 5, s["lost_on_network"]),
            ("3 late frames, the longest 50 ms", m["on_screen_for"].get("2 refreshes") == 2
             and m["on_screen_for"].get("3 refreshes") == 1 and abs(m["longest_ms"] - 50) < 1, m["on_screen_for"]),
            ("59.94 Hz", m["screen_hz"] == 59.94, m["screen_hz"]),
            ("half the pictures are new", abs(m["new_pictures_per_second"] / m["frame_calls_per_second"] - 0.5) < 0.01,
             m["new_pictures_per_second"]),
            ("1 flash", p["one_picture_flashes"] == 1, p["flash_list"]),
            ("1 freeze of about 0.5 s", len(p["unchanged"]) == 1 and 400 < p["unchanged"][0]["ms"] < 550, p["unchanged"]),
            ("video with sound", (out / "video.mp4").exists() and (out / "video.mp4").stat().st_size > 1000, ""),
        ]
    bad = 0
    for name, ok, got in checks:
        bad += not ok
        print(f"{'ok  ' if ok else 'FAIL'} {name}{'' if ok else f': got {got}'}")
    print(f"{bad} failed")
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="what", required=True)
    r = sub.add_parser("record")
    r.add_argument("out", type=Path)
    r.add_argument("--host")
    r.add_argument("--secs", type=float, default=30)
    r.add_argument("--size", default="256x144", help="0x0: sound and frame times only")
    r.add_argument("--every", type=int, default=6, help="each n-th picture")
    r.add_argument("--burst", type=int, default=0, help="this many pictures in a row (up to 32), once")
    r.add_argument("--pool", type=int, default=4, help="MB of the console's memory for pictures")
    r.add_argument("--live", action="store_true", help="play the sound and show the picture")
    sub.add_parser("report").add_argument("out", type=Path)
    sub.add_parser("selftest")
    a = ap.parse_args()
    if a.what == "selftest":
        sys.exit(1 if selftest() else 0)
    if a.what == "report":
        report(a.out)
        return
    w, h = map(int, a.size.split("x"))
    if w % 32 or w > 1280 or h > 720 or not 0 <= a.burst <= 32 or not 1 <= a.every <= 600 or not 1 <= a.pool <= 16:
        sys.exit("--size: a width that is a multiple of 32, up to 1280x720; --burst up to 32; --pool up to 16")
    record(a.out, a.host or host_default(), a.secs, w, h, 1 if a.burst else a.every, a.burst, a.pool, a.live)


if __name__ == "__main__":
    main()
