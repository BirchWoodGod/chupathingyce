#!/usr/bin/env python3
"""Compare two HALO_TICK_HASH runs (port/linux/game/tick_hash.c).

usage: tick_hash_compare.py A B   (A and B are the HALO_TICK_HASH paths)

Prints the first tick the whole-state hashes differ at (or that they agree
over the ticks both runs reached) and, from the per-allocation files, each
allocation that differs with the tick it first differs at, earliest first.
--ignore NAME (repeatable) leaves an allocation out of the verdict."""
import argparse
import struct
import sys


REVERT_WINDOW = 3


def load(path):
    names = [line.rsplit(" ", 1)[0] for line in open(path + ".names", errors="replace")]
    raw = open(path + ".alloc", "rb").read()
    record = 4 + 8 * len(names)
    # A revert (@skip, a death's checkpoint) takes the game clock back: the records split into timelines,
    # keyed (timeline, tick). The last REVERT_WINDOW ticks before a revert are left out: how many ticks the
    # tick thread ran between the revert being asked for and it landing is the frame loop's timing, and
    # those ticks hold a half-reverted state; two identical runs differ only there.
    ticks = {}
    timeline = 0
    last = -1
    history = []
    for offset in range(0, len(raw) - record + 1, record):
        time = struct.unpack_from("<I", raw, offset)[0]
        if time <= last:
            for key in history[-REVERT_WINDOW:]:
                ticks.pop(key, None)
            timeline += 1
            history = []
        last = time
        history.append((timeline, time))
        ticks[(timeline, time)] = struct.unpack_from("<%dQ" % len(names), raw, offset + 4)
    return names, ticks


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("a")
    parser.add_argument("b")
    parser.add_argument("--ignore", action="append", default=[])
    args = parser.parse_args()
    names_a, ticks_a = load(args.a)
    names_b, ticks_b = load(args.b)
    if len(names_a) != len(names_b):
        sys.exit("the runs allocated different game states")
    common = sorted(set(ticks_a) & set(ticks_b))
    first = {}
    for time in common:
        for index, (x, y) in enumerate(zip(ticks_a[time], ticks_b[time])):
            if x != y and index not in first:
                first[index] = time
    print("ticks compared: %d (%d..%d)" % (len(common), common[0][1] if common else 0, common[-1][1] if common else 0))
    verdict = [i for i in first if names_a[i] not in args.ignore]
    for index in sorted(first, key=lambda i: first[i]):
        print("  %-40s first differs at tick %d (timeline %d)%s" % (names_a[index], first[index][1], first[index][0],
              " (ignored)" if names_a[index] in args.ignore else ""))
    print("IDENTICAL" if not verdict else "DIFFERENT")
    return 0 if not verdict else 1


if __name__ == "__main__":
    sys.exit(main())
