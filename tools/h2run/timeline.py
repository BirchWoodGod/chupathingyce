#!/usr/bin/env python3
"""timeline.py RUN.LOG DIR EXPECTED.txt MODE

One harness run's log (tools/h2run.sh: the "h2run" lines of
port/linux/game/h2_run.c, @autoplay's steps, checkpoints, errors) made into
  DIR/timeline.txt     every event, game time (m:ss.t), tick and wall seconds
  DIR/divergence.txt   the run against the expected beats (expected.py):
                       missing, out of order, too soon (less than the script's
                       own sleeps), not expected; the engine's missing-thing lines
  DIR/result.json      the summary row (report.py)
  DIR/result.txt       one line
If EXPECTED.txt is not there, DIR/scripts.tsv (the run's script dump) makes
DIR/expected.txt and that is used."""
import json
import os
import re
import subprocess
import sys

LINE = re.compile(r'h2run (-?\d+) (\d+) (\S+) (.*)$')
CALL_THREAD = re.compile(r' \[([^\]]*)\]$')
ERRORS = re.compile(r'assert|halt_and_catch|EXCEPTION|Segmentation|SIGSEGV|stack overflow|corrupted stack|skip loop|'
                    r'bad script index|syntax error|i couldn\'t', re.I)
MISSING = re.compile(r'no loaded |: no objects\\|not in this map|: no such |cannot be read|not found [1-9]|'
                     r'[1-9]\d* of kinds? with no stand-in left out|of objects not there [1-9]|no stand-in for|'
                     r'cannot be played|no device position animation', re.I)
STAND_IN = re.compile(r'h2 scripts: first call of (\S+) \((\w+) stand-in\)')


def clock(tick):
    s = max(tick, 0) / 30.0
    return f"{int(s // 60)}:{s % 60:04.1f}"


def load_expected(path):
    beats = []
    if not path or not os.path.exists(path):
        return beats
    for line in open(path, encoding='latin-1'):
        if line.startswith('#') or not line.strip():
            continue
        p = line.rstrip('\n').split('\t')
        if len(p) >= 5:
            beats.append({'kind': p[0], 'name': p[1], 'script': p[2], 'cond': p[3] == '+', 'gap': int(p[4])})
    return beats


def run_key(kind, text):
    """the (kind, name) an event fires, as expected.py names beats"""
    words = CALL_THREAD.sub('', text).split()
    if not words:
        return None
    if kind == 'script' and words[0] == 'start' and len(words) > 1:
        return ('script', words[1])
    if kind == 'wake' and len(words) > 1:
        return ('script', words[1])
    if kind == 'squad' and words[0] in ('ai_place', 'ai_place_in_vehicle') and len(words) > 1:
        return ('squad', words[1])
    if kind == 'bsp' and words[0] == 'switch_bsp_by_name' and len(words) > 1:
        return ('bsp', words[1])
    if kind == 'bsp' and words[0] == 'switch_bsp' and len(words) > 1:
        return ('bsp', words[1])
    if kind == 'segment' and len(words) > 1:
        return ('segment', words[1])
    if kind == 'cine' and words[0] == 'cinematic_set_title' and len(words) > 1:
        return ('title', words[1])
    if kind == 'music' and words[0] == 'sound_looping_start' and len(words) > 1:
        return ('music', words[1])
    if kind == 'save' and words[0].startswith('game_save'):
        return ('save', words[0])
    if kind == 'won' and words[0] in ('game_won', 'game_lost'):
        return ('won', words[0])
    return None


def main():
    log, out, expected_path, mode = sys.argv[1:5]
    mission = os.path.basename(os.path.normpath(out)).replace('-real', '').replace('-vita', '')
    if not os.path.exists(expected_path) and os.path.exists(os.path.join(out, 'scripts.tsv')):
        expected_path = os.path.join(out, 'expected.txt')
        with open(expected_path, 'w') as f:
            subprocess.call([sys.executable, os.path.join(os.path.dirname(__file__), 'expected.py'),
                             os.path.join(out, 'scripts.tsv'), mission], stdout=f)
    expected = load_expected(expected_path)

    events = []          # (tick, wall_s, kind, text)
    tick, wall = 0, 0.0
    errors, missing, stand_ins = [], {}, []
    in_level = False
    exit_code = None
    for raw in open(log, encoding='latin-1', errors='replace'):
        line = raw.rstrip('\n')
        body = line[len('halo-linux: '):] if line.startswith('halo-linux: ') else line
        m = LINE.search(body)
        if m:
            t, ms, kind, text = int(m.group(1)), int(m.group(2)), m.group(3), m.group(4)
            if kind == 'harness' and text.startswith('level '):
                in_level = True
            if t >= 0:
                tick = t
            wall = ms / 1000.0
            events.append((tick, wall, kind, text))
            if kind == 'harness' and ('skip loop' in text or text.startswith('end: stuck')):
                errors.append(f"[{clock(tick)}] harness: {text}")
            continue
        if line.startswith('exit '):
            exit_code = line[5:].strip()
            continue
        if not in_level:
            continue
        if body.startswith('autoplay: ') and not body.startswith('autoplay:   '):
            events.append((tick, wall, 'step', body[10:]))
        elif body.startswith('checkpoint: ') and ('safe after' in body or 'not taken' in body or 'given up' in body):
            events.append((tick, wall, 'checkpoint', body[12:]))
        elif body.startswith('test command: wait') or body.startswith('test command: @clear'):
            events.append((tick, wall, 'harness', body[14:]))
        s = STAND_IN.search(body)
        if s:
            stand_ins.append(f"{s.group(1)} ({s.group(2)})")
            events.append((tick, wall, 'stand-in', f"{s.group(1)} ({s.group(2)} stand-in) first called"))
        if ERRORS.search(body) and 'h2run' not in body:
            errors.append(f"[{clock(tick)}] {body[:220]}")
        elif MISSING.search(body):
            key = re.sub(r'\d+', 'N', body)[:200]
            missing.setdefault(key, body[:220])

    won = any(k == 'won' and t.startswith('level won') for _, _, k, t in events)
    ended = [t for _, _, k, t in events if k == 'harness' and t.startswith('end: ')]
    last_tick = max([e[0] for e in events] or [0])
    deaths = sum(1 for e in events if e[2] == 'death')
    # (a revert right after the harness's skip is the skip's own - the
    # cinematic's skip save taken back to - not the game's)
    reverts = 0
    last_skip = -1000
    for t, _, k, text in events:
        if k == 'harness' and text.startswith('skip'):
            last_skip = t
        if k == 'revert' and text.startswith('the game went back') and not (0 <= t - last_skip < 120 or t <= last_skip):
            reverts += 1
    steps = sum(1 for e in events if e[2] == 'harness' and (e[3] == 'step' or re.match(r'step \d+$', e[3])))
    assists = sum(1 for e in events if e[2] == 'harness' and e[3].startswith('assist'))
    kills = sum(1 for e in events if e[2] == 'step' and ('killed' in e[3]))

    # timeline.txt
    with open(os.path.join(out, 'timeline.txt'), 'w') as f:
        f.write(f"# {mission} ({mode}): {'COMPLETED' if won else 'not completed'}; {ended[-1] if ended else 'no end line'}"
                f"; game {clock(last_tick)} ({last_tick} ticks), wall {wall:.0f} s\n")
        f.write("#  game      tick    wall  kind       event\n")
        for t, w, k, text in events:
            f.write(f"{clock(t):>8} {t:7d} {w:7.1f}  {k:<10} {text}\n")

    # divergences
    fired = {}
    for t, _, k, text in events:
        key = run_key(k, text)
        if key and key not in fired:
            fired[key] = t
    expected_keys = []
    seen = set()
    for b in expected:
        key = (b['kind'], b['name'])
        if key not in seen:
            seen.add(key)
            expected_keys.append((key, b))
    must = [(k, b) for k, b in expected_keys if not b['cond'] and k[0] != 'save']
    fired_must = [k for k, _ in must if k in fired]
    # (the furthest expected beat reached: what lies past it was not reached,
    # when the run did not finish)
    furthest = max([i for i, (k, _) in enumerate(expected_keys) if k in fired] or [-1])
    lines = []
    lines.append(f"# {mission} ({mode}) against {os.path.relpath(expected_path, out) if expected_path else 'nothing'}")
    lines.append(f"# completed: {'yes' if won else 'no'}; unconditional beats fired {len(fired_must)}/{len(must)}; "
                 f"conditional fired {sum(1 for k, b in expected_keys if b['cond'] and k in fired)}/"
                 f"{sum(1 for k, b in expected_keys if b['cond'])}")
    miss, unreached = [], []
    for i, (k, b) in enumerate(expected_keys):
        if b['cond'] or k[0] == 'save' or k in fired:
            continue
        (miss if won or i < furthest else unreached).append(f"  {k[0]:<8} {k[1]}  (in {b['script']})")
    if miss:
        lines.append(f"\n## MISSING: expected (unconditional), never fired - {len(miss)}")
        lines += miss
    if unreached:
        lines.append(f"\n## NOT REACHED: past the last beat the run got to - {len(unreached)}")
        lines += unreached[:60] + ([f"  ... {len(unreached) - 60} more"] if len(unreached) > 60 else [])
    # (order: mission segments and BSP switches, as the scripts order them)
    order = {k: i for i, (k, _) in enumerate(expected_keys)}
    seq = [(t, k) for k, t in sorted(fired.items(), key=lambda kv: kv[1]) if k[0] in ('segment', 'bsp') and k in order]
    inversions = []
    for (t1, k1), (t2, k2) in zip(seq, seq[1:]):
        if order[k2] < order[k1] and t2 > t1 + 30:
            inversions.append(f"  {k2[0]} {k2[1]} at {clock(t2)} came after {k1[0]} {k1[1]} at {clock(t1)}: the scripts have it before")
    if inversions:
        lines.append(f"\n## OUT OF ORDER - {len(inversions)}")
        lines += inversions
    # (too soon: a beat less time after its script's last beat than the script's own sleeps)
    # (a beat that comes once in its script only: a repeated one - game_save
    # after game_save - cannot be told apart from its others)
    gaps, seen_count = {}, {}
    for b in expected:
        key = (b['kind'], b['name'], b['script'])
        seen_count[key] = seen_count.get(key, 0) + 1
    for b in expected:
        key = (b['kind'], b['name'], b['script'])
        if b['gap'] > 0 and seen_count[key] == 1 and b['kind'] != 'save':
            gaps[key] = b['gap']
    last_by_script = {}
    soon = []
    for t, _, k, text in events:
        if k == 'revert':
            last_by_script = {}
        key = run_key(k, text)
        thread = CALL_THREAD.search(text)
        script = thread.group(1) if thread else None
        if key is None or not script:
            continue
        g = gaps.get((key[0], key[1], script))
        if g and script in last_by_script and t - last_by_script[script] < g - 1:
            soon.append(f"  {key[0]} {key[1]} at {clock(t)}: {t - last_by_script[script]} ticks after {script}'s last beat, "
                        f"its sleeps alone are {g}")
        last_by_script[script] = t
    if soon:
        lines.append(f"\n## TOO SOON (sooner than the script's own sleeps) - {len(soon)}")
        lines += soon
    unexpected = sorted({f"  {k[0]:<8} {k[1]}" for k in fired if (k[0] in ('squad', 'segment', 'title') or
                         (k[0] == 'bsp' and not k[1].isdigit())) and expected and k not in order})
    if unexpected:
        lines.append(f"\n## FIRED, NOT IN THE EXPECTED WALK (command scripts, scripts the walk does not reach) - {len(unexpected)}")
        lines += unexpected
    # (pacing: each script's squads placed, the times between them)
    placements = {}
    for t, _, k, text in events:
        key = run_key(k, text)
        thread = CALL_THREAD.search(text)
        if key and key[0] == 'squad' and thread:
            placements.setdefault(thread.group(1), []).append((t, key[1]))
    waves = [(s, p) for s, p in placements.items() if len(p) >= 3]
    if waves:
        lines.append("\n## PACING: scripts that placed 3 or more squads (seconds between placements)")
        for s, p in sorted(waves, key=lambda sp: sp[1][0][0]):
            steps_ = ', '.join(f"{n}@{clock(t)}" + (f" (+{(t - p[i - 1][0]) / 30:.0f}s)" if i else '') for i, (t, n) in enumerate(p))
            lines.append(f"  {s}: {steps_}")
    if errors:
        lines.append(f"\n## ERRORS / ASSERTS - {len(errors)}")
        lines += ['  ' + e for e in errors[:40]]
    if missing:
        lines.append(f"\n## MISSING THINGS the engine logged - {len(missing)} kinds")
        lines += ['  ' + v for v in list(missing.values())[:60]]
    if stand_ins:
        lines.append(f"\n## STAND-INS called (Halo 2 functions not made here) - {len(stand_ins)}")
        lines += ['  ' + s for s in stand_ins]
    with open(os.path.join(out, 'divergence.txt'), 'w') as f:
        f.write('\n'.join(lines) + '\n')

    result = {
        'mission': mission, 'mode': mode, 'completed': won, 'end': ended[-1] if ended else (f"exit {exit_code}" if exit_code else '?'),
        'game_seconds': round(last_tick / 30.0, 1), 'wall_seconds': round(wall, 1),
        'beats_fired': len(fired_must), 'beats_expected': len(must),
        'deaths': deaths, 'reverts': reverts, 'errors': len(errors), 'missing': len(missing), 'stand_ins': len(stand_ins),
        'steps': steps, 'assists': assists, 'kills': kills, 'missing_beats': len(miss), 'unreached': len(unreached),
        'out_of_order': len(inversions), 'too_soon': len(soon), 'exit': exit_code,
        'top': (miss[:3] + inversions[:2] + soon[:2] + errors[:2]),
    }
    with open(os.path.join(out, 'result.json'), 'w') as f:
        json.dump(result, f, indent=1)
    with open(os.path.join(out, 'result.txt'), 'w') as f:
        f.write(f"{'COMPLETED' if won else 'NOT completed'} in {clock(last_tick)} game, {wall:.0f} s wall; beats "
                f"{len(fired_must)}/{len(must)}; deaths {deaths}, reverts {reverts}, errors {len(errors)}, missing {len(missing)}, "
                f"{len(miss)} missing beats, {len(inversions)} out of order, {len(soon)} too soon\n")


if __name__ == '__main__':
    main()
