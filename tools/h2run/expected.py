#!/usr/bin/env python3
"""expected.py DUMP.tsv MISSION > tools/h2run/expected/MISSION.txt

A mission's expected beats, in script order, from its compiled scripts as the
game read them out of the player's own MCC map (HALO_H2_SCRIPT_DUMP_FILE: one
line a script - name, type, text; port/linux/game/h2_scripts.c). The walk
starts at the startup scripts and follows static calls (inlined) and wakes
(each woken script walked once, where it is first woken). Written out are
names only - scripts, squads, BSPs, mission segments, titles, music tags - and
the ticks of the plain sleeps between a script's beats (min_gap: the least time
the script itself puts between one beat and the next), never script text.

Columns: kind, name, script (whose beat), cond (inside an if/cond branch:
may rightly not fire), min_gap (ticks since that script's last beat, sleeps
only; 0 none or unknown)."""
import re
import sys

STARTUP, DORMANT, CONTINUOUS, STATIC, STUB = 0, 1, 2, 3, 4


def tokens(text):
    return re.findall(r'\(|\)|[^\s()]+', text)


def parse(text):
    out = []
    stack = [out]
    for t in tokens(text):
        if t == '(':
            node = []
            stack[-1].append(node)
            stack.append(node)
        elif t == ')':
            if len(stack) > 1:
                stack.pop()
        else:
            stack[-1].append(t)
    return out[0] if out and isinstance(out[0], list) else out


def short(value):
    """a compiled short constant ("#-65491": the low 16 bits)"""
    if value.startswith('#'):
        v = int(value[1:]) & 0xFFFF
        return v - 0x10000 if v & 0x8000 else v
    try:
        return int(float(value))
    except ValueError:
        return None


def flat(e):
    return e if isinstance(e, str) else ' '.join(flat(x) for x in e)


def main():
    dump, mission = sys.argv[1], sys.argv[2]
    scripts, kinds = {}, {}
    for line in open(dump, encoding='latin-1'):
        parts = line.rstrip('\n').split('\t')
        if len(parts) < 3:
            continue
        name, kind, text = parts[0], int(parts[1]), parts[2]
        kinds[name] = kind
        scripts[name] = parse(text)
    beats = []
    walked = set()
    gap = {}

    def beat(kind, name, script, cond):
        beats.append((kind, name, script, '+' if cond else '-', gap.get(script, 0)))
        gap[script] = 0

    def walk(e, script, cond, stack):
        if not isinstance(e, list) or not e:
            return
        head = e[0]
        if isinstance(head, list):
            for x in e:
                walk(x, script, cond, stack)
            return
        args = e[1:]
        first = args[0] if args and isinstance(args[0], str) else None
        if head == 'sleep' and first:
            v = short(first)
            # (a lower bound: a branch's sleeps may not run)
            if v and v > 0 and not cond:
                gap[script] = gap.get(script, 0) + v
            return
        if head == 'wake' and first:
            beat('script', first, script, cond)
            if first in scripts and first not in walked:
                walked.add(first)
                walk(scripts[first], first, cond, stack + [first])
            return
        if head in ('ai_place', 'ai_place_in_vehicle') and first:
            beat('squad', first, script, cond)
        elif head in ('switch_bsp_by_name',) and first:
            beat('bsp', first, script, cond)
        elif head == 'switch_bsp' and first:
            beat('bsp', str(short(first)), script, cond)
        elif head == 'data_mine_set_mission_segment' and first:
            beat('segment', first, script, cond)
        elif head == 'cinematic_set_title' and first:
            beat('title', first, script, cond)
        elif head == 'sound_looping_start' and first:
            beat('music', first, script, cond)
        elif head.startswith('game_save'):
            beat('save', head, script, cond)
        elif head in ('game_won', 'game_lost'):
            beat('won', head, script, cond)
        if head in kinds and kinds[head] in (STATIC, STUB) and head not in stack:
            walk(scripts[head], script, cond, stack + [head])
            return
        if head in ('if', 'cond', 'begin_random'):
            # (if: its condition is always evaluated, its branches may not run)
            if head == 'if':
                walk(args[0] if args else None, script, cond, stack)
                # ((if (> (player_count) 0) (start)): a level's whole mission,
                # always run in a game with players - not a branch)
                certain = bool(args) and isinstance(args[0], list) and 'player_count' in flat(args[0]) and \
                    args[0][0] in ('>', '>=')
                if args[1:]:
                    walk(args[1], script, cond if certain else True, stack)
                for x in args[2:]:
                    walk(x, script, True, stack)
            else:
                for x in args:
                    walk(x, script, True, stack)
            return
        for x in args:
            walk(x, script, cond, stack)

    for name, kind in kinds.items():
        if kind == STARTUP:
            walked.add(name)
            beat('script', name, '-', False)
            walk(scripts[name], name, False, [name])
    print(f"# {mission}: expected beats, derived from the map's compiled scripts by tools/h2run/expected.py")
    print("# names and our own timing data only: kind, name, script, cond (+: inside a branch), min_gap (ticks)")
    for b in beats:
        print('\t'.join(str(x) for x in b))


if __name__ == '__main__':
    main()
