#!/usr/bin/env python3
"""Sanity-check the Demon Tower maps in games/demontower/levels.c.

    python3 tools/check_levels.py

Checks: row widths, closed border, legal characters, door placement, exactly one P,
that the exit switch and every monster/item can be reached from the start, and the
entity/door limits from game_internal.h. Prints each map with a summary.
"""
import os
import re
import sys
from collections import deque

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = open(os.path.join(HERE, "..", "games", "demontower", "levels.c")).read()

WALLS = set("#BGTX")
FLOOR = set(".PQSidbha")
MONSTERS = set("id")
THINGS = set("idbha")
MAX_ENTS, MAX_DOORS, MAX_SPAWNS = 56, 24, 8

arrays = {n: re.findall(r'"([^"]*)"', body)
          for n, body in re.findall(r"static const char \*const (\w+)\[\] = \{(.*?)\};", SRC, re.S)}
levels = re.findall(r'\{\s*"([^"]+)",\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\w+)\s*\}', SRC)

ok = True
def fail(msg):
    global ok
    ok = False
    print("  ERROR:", msg)

for name, w, h, a1, a2, arr in levels:
    w, h = int(w), int(h)
    rows = arrays[arr]
    dm = "DM" in arr
    print(f"\n== {name} ({arr}) {w}x{h}{' deathmatch' if dm else ''}")
    for r in rows:
        print("   " + r)
    if len(rows) != h:
        fail(f"{len(rows)} rows, struct says {h}")
    for y, r in enumerate(rows):
        if len(r) != w:
            fail(f"row {y} has {len(r)} chars, struct says {w}")
    if not ok:
        continue
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            if c not in WALLS | FLOOR | {"D"}:
                fail(f"bad char {c!r} at {x},{y}")
            if (x in (0, w - 1) or y in (0, h - 1)) and c not in WALLS:
                fail(f"border not closed at {x},{y} ({c!r})")
            if c == "D":
                horiz = r[x - 1] in WALLS and r[x + 1] in WALLS and rows[y - 1][x] not in WALLS and rows[y + 1][x] not in WALLS
                vert = rows[y - 1][x] in WALLS and rows[y + 1][x] in WALLS and r[x - 1] not in WALLS and r[x + 1] not in WALLS
                if not (horiz or vert):
                    fail(f"door at {x},{y} is not set in a straight wall")
    cells = [(x, y, c) for y, r in enumerate(rows) for x, c in enumerate(r)]
    starts = [(x, y) for x, y, c in cells if c == "P"]
    if len(starts) != 1:
        fail(f"need exactly one P, found {len(starts)}")
        continue
    if dm and sum(c in "PQS" for _, _, c in cells) < 2:
        fail("deathmatch needs P, Q and some S spawns")
    seen = {starts[0]}
    q = deque(starts)
    while q:
        x, y = q.popleft()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if (nx, ny) not in seen and rows[ny][nx] not in WALLS:
                seen.add((nx, ny))
                q.append((nx, ny))
    unreachable = [(x, y, c) for x, y, c in cells if c in THINGS | set("QS") and (x, y) not in seen]
    if unreachable:
        fail(f"unreachable things: {unreachable}")
    exits = [(x, y) for x, y, c in cells if c == "X"]
    if not dm:
        if not exits:
            fail("no exit switch X")
        elif not any((x + dx, y + dy) in seen for x, y in exits for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
            fail("exit switch can't be reached")
    ents = sum(c in THINGS for _, _, c in cells)
    doors = sum(c == "D" for _, _, c in cells)
    spawns = sum(c in "PQS" for _, _, c in cells)
    mons = sum(c in MONSTERS for _, _, c in cells)
    if ents > MAX_ENTS - 16:
        fail(f"{ents} things leaves too little room for fireballs (MAX_ENTS {MAX_ENTS})")
    if doors > MAX_DOORS:
        fail(f"{doors} doors > MAX_DOORS {MAX_DOORS}")
    if spawns > MAX_SPAWNS:
        fail(f"{spawns} spawns > MAX_SPAWNS {MAX_SPAWNS}")
    counts = {c: sum(cc == c for _, _, cc in cells) for c in "idbha"}
    print(f"   monsters {mons} (imps {counts['i']}, demons {counts['d']}), barrels {counts['b']}, "
          f"health {counts['h']}, ammo {counts['a']}, doors {doors}, things {ents}")

print("\nALL LEVELS OK" if ok else "\nPROBLEMS FOUND")
sys.exit(0 if ok else 1)
