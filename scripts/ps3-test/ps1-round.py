#!/usr/bin/env python3
"""ps1-round.py LABEL OPTS_FILE GAMES_FILE [KEY=VALUE...] - one round of PlayStation games on the PS3.

RetroRSX must be running. For each content path in GAMES_FILE (one PS3 path a line): closes the running
game, writes the PlayStation core's options (OPTS_FILE, a saved PCSX-ReARMed.opt, with KEY=VALUE on top),
starts the game, measures FPS twice (after the start, and after a minute of Start and Cross presses),
saves the log (and takes a screenshot with SHOT=1). A row per game goes to OUT/results.tsv.

  OUT=~/.playwright-mcp/output/ps1-ps3-<date> PS3_IP=... ps1-round.py rsx saved.opt games.txt \\
      pcsx_rearmed_ps3_renderer=rsx_2x pcsx_rearmed_ps3_frame_times=enabled
"""
import os, re, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ps3

CORE = "/dev_hdd0/game/RRSX00001/USRDIR/cores/pcsx_rearmed_libretro_psl1ght.SELF"
USER = "/dev_hdd0/home/00000001/retrorsx"
OPT = USER + "/config/PCSX-ReARMed/PCSX-ReARMed.opt"


def status():
    return (ps3.udp("GET_STATUS", 2) or "").strip()


def wait(pattern, secs):
    end = time.time() + secs
    while time.time() < end:
        s = status()
        if re.search(pattern, s):
            return s
        time.sleep(3)
    return None


def count():
    for i in range(4):  # a reply is lost now and then over Wi-Fi
        try:
            return ps3.frame_count()
        except RuntimeError:
            if i == 3:
                raise
            time.sleep(1)


def fps(secs=10):
    n1, t1 = count()
    time.sleep(secs)
    n2, t2 = count()
    return (n2 - n1) / (t2 - t1)


def press(button, hold=0.15):
    ps3.udp(f"SET_INPUT 1 {button} 1", 0.2)
    time.sleep(hold)
    ps3.udp(f"SET_INPUT 1 {button} 0", 0.2)


def options(base, sets):
    lines = [l for l in open(base).read().splitlines() if l.split(" = ")[0] not in sets]
    lines += [f'{k} = "{v}"' for k, v in sets.items()]
    return ("\n".join(sorted(lines)) + "\n").encode()


def log_text():
    try:
        return ps3.ftp_get(USER + "/retroarch-log.txt").decode("utf-8", "replace")
    except Exception as e:
        return f"(no log: {e})"


def frame_times(log):
    rows = re.findall(r"frame times: (\d+) frames, per frame: drawing ([\d.]+) ms, picture out ([\d.]+) ms, "
                      r"retro_run ([\d.]+) ms", log)
    if not rows:
        return "-"
    last = rows[-10:]
    avg = lambda i: sum(float(r[i]) for r in last) / len(last)
    return f"{avg(0):.0f} frames/s, drawing {avg(1):.2f}, out {avg(2):.2f}, retro_run {avg(3):.2f} ms"


def main():
    label, base, games = sys.argv[1:4]
    sets = dict(a.split("=", 1) for a in sys.argv[4:])
    out = ps3.out_dir()
    for path in [l.strip() for l in open(games) if l.strip() and not l.startswith("#")]:
        name = os.path.splitext(os.path.basename(path))[0]
        short = re.sub(r"[^A-Za-z0-9]+", "-", name).strip("-")[:28]
        if status().startswith("GET_STATUS PLAYING") or "PLAYING" in status():
            ps3.udp("CLOSE_CONTENT", 1)
            wait("CONTENTLESS", 40)
            time.sleep(3)
        ps3.ftp_put(options(base, sets), OPT)
        ps3.udp(f"LOAD_CONTENT {CORE}|{path}", 1)
        time.sleep(8)
        s = wait("PLAYING", 150)
        row = [label, name]
        if not s:
            row += ["NO-START", status()]
            log = log_text()
        else:
            time.sleep(40)
            f1 = fps()
            for i in range(20):
                press("start" if i % 2 == 0 else "a")
                time.sleep(3)
            f2 = fps()
            shot = "-"
            if os.environ.get("SHOT"):  # off by default: on the PS3 a screenshot can stall the game
                try:
                    ps3.cmd_shot([f"{label}-{short}"])
                    shot = "ok"
                except BaseException as e:
                    shot = f"shot failed: {e}"
            log = log_text()
            row += [f"{f1:.1f}", f"{f2:.1f}", frame_times(log), status(), shot]
        open(os.path.join(out, f"{label}-{short}.log"), "w").write(log)
        notes = [l.strip()[:160] for l in log.splitlines()
                 if re.search(r"RSX renderer|console's own BIOS|\[ERROR\]|lightrec.*(fail|error)", l, re.I)]
        row.append(" | ".join(dict.fromkeys(notes[:6])))
        line = "\t".join(row)
        print(line, flush=True)
        open(os.path.join(out, "results.tsv"), "a").write(line + "\n")
    if "PLAYING" in status():
        ps3.udp("CLOSE_CONTENT", 1)
        wait("CONTENTLESS", 40)


if __name__ == "__main__":
    main()
