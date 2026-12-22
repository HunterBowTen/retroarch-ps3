#!/usr/bin/env python3
"""Cuts RetroArch's griffin.c into parts that compile side by side.

    scripts/split-griffin.py GRIFFIN_C N [PREPROCESSED]

griffin.c includes all of RetroArch, one long compile on a single CPU core (about 6 minutes
on the test Mac). This writes griffin_part1.c to griffin_partN.c next to it: each has
griffin.c's preamble (its defines) and a run of its lines, cut at a section or an #include where no #if is open.
Code the preamble includes (verbosity.c) goes in part 1 only, and every part includes the
PS3 headers that later sections use without including them, and replays the #define and
#undef lines the earlier parts made outside any #if. A part is rewritten only when
its text changes, so make does not recompile it for nothing. Prints the objects, in order.

Parts are balanced by the lines of code each section gives the compiler: PREPROCESSED is
griffin.c run through the preprocessor with the build's flags (gcc -E, about 2 seconds),
whose line markers say which line of griffin.c each line came from. Without it, by the
bytes of the files each section includes, which counts code the PS3 build leaves out.
"""
import re
import sys
from pathlib import Path

PS3_HEADERS = [
    "#if defined(__PSL1GHT__)",
    "#include <sysmodule/sysmodule.h>",
    "#include <net/netctl.h>",
    "#include <defines/ps3_defines.h>",
    "#include <malloc.h>",
    "#endif",
]


def macros(lines):
    """The #define and #undef lines outside any #if, with their continuation lines: what a
    later part needs of the state the earlier code set up."""
    out, depth, cont = [], 0, False
    for line in lines:
        if cont:
            out.append(line)
            cont = line.endswith("\\")
            continue
        if line.startswith("#if"):
            depth += 1
        elif line.startswith("#endif"):
            depth -= 1
        elif depth == 0 and re.match(r"#\s*(define|undef)\b", line):
            out.append(line)
            cont = line.endswith("\\")
    return out


def main():
    src, n = Path(sys.argv[1]), int(sys.argv[2])
    lines = src.read_text(encoding="utf-8", errors="surrogateescape").split("\n")
    depth, heads, incs = 0, [], []
    for i, line in enumerate(lines):
        if line.startswith("#if"):
            depth += 1
        elif line.startswith("#endif"):
            depth -= 1
        elif depth == 0 and line.startswith("/*===="):
            heads.append(i)
        elif depth == 0 and line.startswith('#include "'):
            incs.append(i)
    # a section's banner is two "====" lines: a section starts at the first of them.
    # A part may also start at an #include outside any #if, inside a big section (MENU
    # is a quarter of RetroArch).
    banners = [heads[0]] + [h for p, h in zip(heads, heads[1:]) if h - p > 3]
    starts = sorted(set(banners) | {i for i in incs if i > banners[0]})
    pre = lines[:starts[0]]
    secs = [lines[a:b] for a, b in zip(starts, starts[1:] + [len(lines)])]
    weight = [1] * len(secs)
    if len(sys.argv) > 3:
        # each line of compiled code counts for the line of griffin.c it came through
        sec_of = [0] * (len(lines) + 2)
        k = -1
        for i in range(len(lines)):
            while k + 1 < len(starts) and starts[k + 1] <= i:
                k += 1
            sec_of[i + 1] = max(k, 0)
        here, name = 0, src.name
        with open(sys.argv[3], encoding="utf-8", errors="surrogateescape") as f:
            for line in f:
                if line.startswith("# "):
                    m = re.match(r'# (\d+) "([^"]*)"', line)
                    if m and m.group(2).endswith(name):
                        here = int(m.group(1))
                elif line.strip() and here < len(sec_of):
                    weight[sec_of[here]] += 1
    else:
        def size(line):
            m = re.match(r'#include "([^"]+)"', line)
            f = src.parent / m.group(1) if m else None
            return f.stat().st_size if f and f.is_file() else 0
        weight = [sum(size(l) for l in s) + 1 for s in secs]
    total, acc, part, parts = sum(weight), 0, 0, [[] for _ in range(n)]
    for sec, w in zip(secs, weight):
        if acc >= total * (part + 1) / n and part < n - 1:
            part += 1
        parts[part].append(sec)
        acc += w
    objs, carried = [], []
    for k, secs_k in enumerate(parts, 1):
        head = pre if k == 1 else [l for l in pre if not re.match(r'#include "[^"]*\.c"', l)]
        text = "\n".join(head + PS3_HEADERS + carried + [f"/* part {k} of griffin.c */"]
                         + [l for s in secs_k for l in s])
        carried += macros([l for s in secs_k for l in s])
        out = src.with_name(f"griffin_part{k}.c")
        if not out.exists() or out.read_text(encoding="utf-8", errors="surrogateescape") != text:
            out.write_text(text, encoding="utf-8", errors="surrogateescape")
        objs.append(f"griffin/griffin_part{k}.o")
    print(" ".join(objs))


if __name__ == "__main__":
    main()
