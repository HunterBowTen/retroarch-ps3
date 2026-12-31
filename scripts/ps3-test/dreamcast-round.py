#!/usr/bin/env python3
"""dreamcast-round.py LABEL GAMES_FILE [SECS] - one round of Dreamcast games on the PS3.

RetroRSX must be running, with the core installed (dreamcast.py install or a whole build) and its options
set (dreamcast.py opt). For each content path in GAMES_FILE (one PS3 path a line): closes the running game,
starts the game, waits SECS (default 45), takes a screenshot, presses Start and A for a minute, takes a
second screenshot, and saves the log. A row per game goes to OUT/results.tsv: the fields a second the core
logged (lowest, average, last), the memory left, and the log's errors.

  OUT=~/.playwright-mcp/output/dreamcast-ps3-<date> PS3_IP=... dreamcast-round.py first games.txt
"""
import os, re, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ps3

CORE = f"{ps3.CORES}/notdc_libretro_psl1ght.SELF"


def status():
    return (ps3.udp("GET_STATUS", 2) or "").strip()


def wait(pattern, secs):
    end = time.time() + secs
    while time.time() < end:
        if re.search(pattern, status()):
            return True
        time.sleep(3)
    return False


def press(button, hold=0.15):
    ps3.udp(f"SET_INPUT 1 {button} 1", 0.2)
    time.sleep(hold)
    ps3.udp(f"SET_INPUT 1 {button} 0", 0.2)


def shot(name):
    try:
        ps3.cmd_shot([name])
        return "ok"
    except BaseException as e:  # cmd_shot leaves with sys.exit when no picture comes
        return f"no shot ({e})"


def log_text():
    try:
        return ps3.ftp_get(f"{ps3.USER}/retroarch-log.txt").decode("utf-8", "replace")
    except Exception as e:
        return f"(no log: {e})"


def main():
    label, games = sys.argv[1:3]
    secs = float(sys.argv[3]) if len(sys.argv) > 3 else 45
    out = ps3.out_dir()
    for path in [l.strip() for l in open(games) if l.strip() and not l.startswith("#")]:
        name = os.path.splitext(os.path.basename(path))[0]
        short = re.sub(r"[^A-Za-z0-9]+", "-", name).strip("-")[:24]
        if "PLAYING" in status():
            ps3.udp("CLOSE_CONTENT", 1)
            wait("CONTENTLESS", 40)
            time.sleep(3)
        ps3.udp(f"LOAD_CONTENT {CORE}|{path}", 1)
        time.sleep(8)
        row = [label, name]
        if not wait("PLAYING", 90):
            row += ["NO-START", status()]
        else:
            time.sleep(secs)
            s1 = shot(f"{label}-{short}-1")
            for i in range(20):
                press("start" if i % 4 == 0 else "a")
                time.sleep(3)
            s2 = shot(f"{label}-{short}-2")
            row += [status() or "NO ANSWER", s1, s2]
        log = log_text()
        open(os.path.join(out, f"{label}-{short}.log"), "w").write(log)
        fields = [float(x) for x in re.findall(r"field \d+: ([\d.]+) fields/s", log)][1:]
        left = re.findall(r"memory left (\d+) KB", log)
        if fields:
            row.append(f"fields/s low {min(fields):.1f} avg {sum(fields) / len(fields):.1f} last {fields[-1]:.1f} "
                       f"({len(fields)} s, {sum(f < 58 for f in fields)} below 58); memory left {left[-1] if left else '?'} KB")
        else:
            row.append("no field lines")
        notes = [l.strip()[:140] for l in log.splitlines()
                 if re.search(r"\[ERROR\]|\[pfmem\] O|NTFS: skipped|set aside|BIOS|bad=[1-9]|fail=[1-9]", l)]
        row.append(" | ".join(dict.fromkeys(notes))[:600])
        line = "\t".join(row)
        print(line, flush=True)
        open(os.path.join(out, "results.tsv"), "a").write(line + "\n")
    if "PLAYING" in status():
        ps3.udp("CLOSE_CONTENT", 1)
        wait("CONTENTLESS", 40)


if __name__ == "__main__":
    main()
