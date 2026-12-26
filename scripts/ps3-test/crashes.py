#!/usr/bin/env python3
"""crashes.py: the crash reports the PS3's debug (DEX) kernel writes to /dev_hdd0/packages.

  crashes.py [--all] [--elf FILE]

Lists each ps3core-*.log (RetroRSX's own unless --all), newest first, with the time, the program and the
exception, and saves the logs to OUT (default ~/.playwright-mcp/output/retrorsx-ps3-<date>/crashes).
With --elf (the unstripped ELF of the very build that crashed, e.g. build/src/RetroArch/retroarch_psl1ght.elf
right after its link) the backtrace of a PPU exception gets function names and lines. Reads only; the core
files (ps3core-*.elf, 100 to 450 MB) are listed with their size and left alone.
"""
import datetime, os, re, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ps3

DIR = "/dev_hdd0/packages"


def main():
    every = "--all" in sys.argv
    elf = sys.argv[sys.argv.index("--elf") + 1] if "--elf" in sys.argv else None
    out = os.path.join(os.environ.get("OUT") or os.path.expanduser(
        f"~/.playwright-mcp/output/retrorsx-ps3-{datetime.date.today()}"), "crashes")
    os.makedirs(out, exist_ok=True)
    f = ps3.ftp()
    lines = []
    f.retrlines(f"LIST {DIR}", lines.append)
    sizes = {p[8]: int(p[4]) for p in (line.split(None, 8) for line in lines) if len(p) == 9}
    logs = sorted((n for n in sizes if re.match(r"ps3core-\d+-0x[0-9a-f]+-.*\.log$", n)), reverse=True)
    shown = 0
    for name in logs:
        stamp, program = re.match(r"ps3core-(\d+)-0x[0-9a-f]+-(.*)\.log$", name).groups()
        path = os.path.join(out, name)
        if not os.path.exists(path):
            with open(path, "wb") as o:
                f.retrbinary(f"RETR {DIR}/{name}", o.write)
        text = open(path, errors="replace").read()
        proc = re.search(r"Proc name\s*:\s*(\S+)", text)
        ours = "_libretro_psl1ght" in program or (proc and "/RRSX" in proc.group(1))
        if not (every or ours):
            continue
        shown += 1
        kind = re.search(r"Exception Info:\s*(\w+)", text)
        what = re.search(r"Type:\s*(.+)", text)
        core = next((f"{n[-8:].lstrip('.')} {sizes[n] >> 20} MB" for n in sizes
                     if n.startswith(name[:-4]) and n != name), "no core file")
        when = datetime.datetime.fromtimestamp(int(stamp)).strftime("%Y-%m-%d %H:%M")
        print(f"{when}  {program}  {kind.group(1) if kind else '?'}: {what.group(1).strip() if what else '?'}  [{core}]")
        if proc and not ours:
            print(f"    {proc.group(1)}")
        thread = re.search(r"Name\s*:\s*(.+)", text)
        if thread:
            print(f"    thread {thread.group(1).strip()}, DAR {(re.search(r'DAR\s*:\s*(\S+)', text) or [0, '-'])[1]}")
        trace = re.findall(r"^\s+(0x[0-9a-f]{16})\s*$", text, re.M)
        pc = re.search(r"PC:\s*(0x[0-9a-f]+)", text)
        addresses = ([pc.group(1)] if pc else []) + [a for a in trace if not a.startswith("0xbadadd")]
        if elf and addresses:
            tool = os.path.join(os.environ.get("PS3DEV", ""), "ppu/bin/ppu-addr2line")
            r = subprocess.run([tool if os.path.exists(tool) else "ppu-addr2line", "-f", "-C", "-e", elf, *addresses],
                               capture_output=True, text=True).stdout.split("\n")
            for i, a in enumerate(addresses):
                print(f"    {a[-8:]}  {r[2 * i] if 2 * i < len(r) else '?'}  {os.path.basename(r[2 * i + 1]) if 2 * i + 1 < len(r) else ''}")
        elif addresses:
            print("    " + " ".join(a[-8:] for a in addresses))
    f.close()
    print(f"{shown} of {len(logs)} crash reports shown; logs in {out}")


if __name__ == "__main__":
    main()
