#!/usr/bin/env python3
"""sheet.py RUN_DIR MISSION MODE [--keep-bmp]     one run's contact sheet
   sheet.py --index OUT                           the runs' overall index

The campaign auto-run harness's shots (tools/h2run.sh, HALO_H2_RUN_SHOTS=1:
port/linux/game/h2_run.c asks for a shot at every beat and step, main.c takes
it, its "h2run ... shot NAME step N at X Y Z bsp B events K: FIRST" line in
run.log) made browsable:

  RUN_DIR/shots/NAME.jpg      the full-size frame (the BMP converted, quality 92;
                              the BMP removed unless --keep-bmp)
  RUN_DIR/thumbs/NAME.jpg     a 320 px wide thumbnail
  RUN_DIR/shots.tsv           one line a shot: number, file, tick, game time, step,
                              position, bsp, flags, the events it shows
  RUN_DIR/index.html          the sheet: thumbnails (click: full size), under each
                              the mission, shot number, step, game time and the
                              events since the shot before (beats, the harness's
                              steps and where @autoplay went, errors)

Flags (to look at first, FINDINGS): BLACK (the frame's mean below 6 of 255),
DARK (below 18), WHITE (above 235), FLAT (almost no detail: a loading or
missing screen), SAME (the same frame as the shot before, the view did not
change though the game went on), ERROR (an assert/halt/exception line since the
shot before), MISSING (a missing-thing line since the shot before).

OUT/index.html: every run under OUT with its result (result.json) and flags."""
import html
import json
import os
import re
import sys

LINE = re.compile(r'h2run (-?\d+) (\d+) (\S+) (.*)$')
SHOT = re.compile(r'(\S+) step (\d+) at (.*?) bsp (-?\d+) events (\d+): ?(.*)$')
ERRORS = re.compile(r'assert|halt_and_catch|EXCEPTION|Segmentation|SIGSEGV|stack overflow|corrupted stack|'
                    r'bad script index|syntax error|i couldn\'t', re.I)
MISSING = re.compile(r'no loaded |: no objects\\|not in this map|: no such |cannot be read|not found [1-9]|'
                     r'[1-9]\d* of kinds? with no stand-in left out|of objects not there [1-9]|no stand-in for|'
                     r'cannot be played|no device position animation', re.I)
# (log lines worth showing under a shot besides the h2run events: where the
# harness went)
CONTEXT = re.compile(r'autoplay: (?!  )(.*)$')
QUIET_KINDS = {'dialogue'}


def clock(tick):
    s = max(tick, 0) / 30.0
    return f"{int(s // 60)}:{s % 60:04.1f}"


def stats(image):
    """mean, standard deviation and a 16x9 grey signature of an image"""
    from PIL import ImageStat
    grey = image.convert('L')
    st = ImageStat.Stat(grey)
    small = grey.resize((16, 9))
    return st.mean[0], st.stddev[0], list(small.tobytes())


def read_run(log_path):
    """the shots in order, each with the events and log lines since the shot before"""
    shots, pending, errors, missing = [], [], [], []
    with open(log_path, encoding='latin-1', errors='replace') as f:
        for raw in f:
            line = raw.rstrip('\n')
            m = LINE.search(line)
            if m:
                tick, kind, text = int(m.group(1)), m.group(3), m.group(4)
                if kind == 'shot':
                    s = SHOT.match(text)
                    if not s:
                        continue
                    shots.append({'name': s.group(1), 'tick': tick, 'step': int(s.group(2)),
                                  'at': s.group(3), 'bsp': int(s.group(4)), 'count': int(s.group(5)),
                                  'first': s.group(6), 'events': pending, 'errors': errors, 'missing': missing})
                    pending, errors, missing = [], [], []
                    continue
                if kind in QUIET_KINDS:
                    continue
                pending.append(f"{clock(tick)} {kind} {text}")
                continue
            c = CONTEXT.search(line)
            if c:
                pending.append(f"  autoplay: {c.group(1)[:200]}")
            if ERRORS.search(line) and 'h2run' not in line:
                errors.append(line.strip()[:240])
                pending.append(f"  ERROR: {line.strip()[:240]}")
            elif MISSING.search(line):
                missing.append(line.strip()[:240])
    return shots, pending, errors


def convert(run_dir, shots, keep_bmp):
    from PIL import Image
    os.makedirs(os.path.join(run_dir, 'thumbs'), exist_ok=True)
    previous = None
    for shot in shots:
        bmp = os.path.join(run_dir, 'shots', shot['name'] + '.bmp')
        jpg = os.path.join(run_dir, 'shots', shot['name'] + '.jpg')
        thumb = os.path.join(run_dir, 'thumbs', shot['name'] + '.jpg')
        shot['flags'] = []
        source = bmp if os.path.exists(bmp) else jpg if os.path.exists(jpg) else None
        if not source:
            shot['flags'].append('NOSHOT')
            shot['file'] = None
            continue
        try:
            image = Image.open(source)
            image.load()
        except OSError:
            shot['flags'].append('NOSHOT')
            shot['file'] = None
            continue
        image = image.convert('RGB')
        if source == bmp:
            image.save(jpg, quality=92)
            if not keep_bmp:
                os.remove(bmp)
        if not os.path.exists(thumb):
            t = image.copy()
            t.thumbnail((320, 320))
            t.save(thumb, quality=80)
        mean, deviation, signature = stats(image)
        shot['mean'], shot['deviation'] = round(mean, 1), round(deviation, 1)
        if mean < 6:
            shot['flags'].append('BLACK')
        elif mean < 18:
            shot['flags'].append('DARK')
        elif mean > 235:
            shot['flags'].append('WHITE')
        if deviation < 4 and mean >= 6:
            shot['flags'].append('FLAT')
        if previous and sum(abs(a - b) for a, b in zip(signature, previous)) < len(signature) * 0.6:
            shot['flags'].append('SAME')
        previous = signature
        shot['file'] = shot['name'] + '.jpg'
    for shot in shots:
        if shot['errors']:
            shot['flags'].append('ERROR')
        if shot['missing']:
            shot['flags'].append('MISSING')


STYLE = """body{background:#111;color:#ddd;font:13px/1.35 sans-serif;margin:12px}
a{color:#8cf}h1{font-size:20px;margin:4px 0}.res{margin:6px 0 12px;color:#bbb}
.grid{display:flex;flex-wrap:wrap;gap:10px}.c{width:324px;background:#1c1c1c;border:2px solid #1c1c1c;padding:3px}
.c img{width:320px;display:block}.c.BLACK,.c.ERROR{border-color:#d33}.c.DARK,.c.WHITE,.c.FLAT,.c.MISSING{border-color:#d93}
.c.SAME{border-color:#776}.l{font-weight:bold;color:#fff}.f{color:#f96;font-weight:bold}
.ev{white-space:pre-wrap;font:11px/1.3 monospace;color:#aaa;max-height:9em;overflow:auto}
details summary{cursor:pointer;color:#8cf}table{border-collapse:collapse}td,th{border:1px solid #333;padding:3px 7px}
.filter{margin:8px 0}"""


def write_sheet(run_dir, mission, mode, shots, tail):
    result = {}
    rpath = os.path.join(run_dir, 'result.json')
    if os.path.exists(rpath):
        result = json.load(open(rpath))
    flagged = sum(1 for s in shots if s['flags'])
    out = [f"<!doctype html><meta charset=utf-8><title>{html.escape(mission)} {mode}</title><style>{STYLE}</style>",
           f"<h1>{html.escape(mission)} ({mode})</h1>",
           f"<div class=res><a href='../index.html'>all runs</a> | {'COMPLETED' if result.get('completed') else 'NOT completed'}"
           f" | {html.escape(result.get('end', ''))} | game {clock(int(result.get('game_seconds', 0) * 30))}"
           f" | beats {result.get('beats_fired', '?')}/{result.get('beats_expected', '?')} | steps {result.get('steps', '?')}"
           f" | errors {result.get('errors', '?')} | {len(shots)} shots, {flagged} flagged"
           f" | <a href='timeline.txt'>timeline</a> | <a href='divergence.txt'>divergence</a> | <a href='shots.tsv'>shots.tsv</a></div>",
           "<div class=filter>show: <a href='#' onclick=\"f('')\">all</a> | <a href='#' onclick=\"f('flag')\">flagged</a></div>",
           "<script>function f(w){for(const c of document.querySelectorAll('.c'))"
           "c.style.display=(!w||c.dataset.flags)?'':'none';return false}</script>",
           "<div class=grid>"]
    for i, s in enumerate(shots, 1):
        flags = ' '.join(s['flags'])
        label = (f"{mission} #{i} step {s['step']} {clock(s['tick'])} ({s['tick']}) bsp {s['bsp']}")
        img = (f"<a href='shots/{s['file']}'><img loading=lazy src='thumbs/{s['file']}'></a>" if s['file']
               else "<div style='height:180px'>no shot</div>")
        events = '\n'.join(html.escape(e[:300]) for e in s['events'][-40:])
        more = f"({len(s['events']) - 40} earlier not shown)\n" if len(s['events']) > 40 else ''
        out.append(f"<div class='c {flags}' data-flags='{flags}'>{img}<div class=l>{html.escape(label)}</div>"
                   + (f"<div class=f>{flags}</div>" if flags else '')
                   + f"<div>{html.escape(s['first'][:160])}</div><div>at {html.escape(s['at'])}</div>"
                   + f"<details><summary>{len(s['events'])} events since the shot before</summary>"
                   + f"<div class=ev>{more}{events}</div></details></div>")
    out.append("</div>")
    if tail:
        out.append("<h3>after the last shot</h3><div class=ev>" + '\n'.join(html.escape(e[:300]) for e in tail[-60:]) + "</div>")
    open(os.path.join(run_dir, 'index.html'), 'w').write('\n'.join(out))
    with open(os.path.join(run_dir, 'shots.tsv'), 'w') as f:
        f.write("n\tfile\ttick\tgame\tstep\tat\tbsp\tmean\tflags\tfirst\n")
        for i, s in enumerate(shots, 1):
            f.write(f"{i}\t{s['file'] or ''}\t{s['tick']}\t{clock(s['tick'])}\t{s['step']}\t{s['at']}\t{s['bsp']}\t"
                    f"{s.get('mean', '')}\t{','.join(s['flags'])}\t{s['first'][:200]}\n")


def run_sheet(run_dir, mission, mode, keep_bmp):
    log = os.path.join(run_dir, 'run.log')
    if not os.path.exists(log):
        return
    shots, tail, _ = read_run(log)
    convert(run_dir, shots, keep_bmp)
    write_sheet(run_dir, mission, mode, shots, tail)
    # (shots of the old kind - a shot line with no step - left as they were)


def write_index(out_dir):
    rows = []
    for name in sorted(os.listdir(out_dir)):
        d = os.path.join(out_dir, name)
        if not os.path.isfile(os.path.join(d, 'index.html')) or not os.path.isfile(os.path.join(d, 'shots.tsv')):
            continue
        r = {}
        if os.path.exists(os.path.join(d, 'result.json')):
            r = json.load(open(os.path.join(d, 'result.json')))
        flags = {}
        n = 0
        for line in open(os.path.join(d, 'shots.tsv')).readlines()[1:]:
            p = line.rstrip('\n').split('\t')
            n += 1
            for fl in filter(None, p[8].split(',')):
                flags[fl] = flags.get(fl, 0) + 1
        rows.append((name, r, n, flags))
    order = ['00a', '01a', '01b', '03a', '03b', '04a', '04b', '05a', '05b', '06a', '06b', '07a', '07b', '08a', '08b',
             'a10', 'a30', 'a50', 'b30', 'b40', 'c10', 'c20', 'c40', 'd20', 'd40']
    rows.sort(key=lambda x: (order.index(x[0][:3]) if x[0][:3] in order else 99, x[0]))
    out = [f"<!doctype html><meta charset=utf-8><title>campaign autoplay</title><style>{STYLE}</style>",
           "<h1>Campaign autoplay: every beat and step</h1>",
           "<div class=res>tools/h2run.sh (FAST: teleports through each mission's trigger volumes in script order; "
           "REAL: on foot). A shot at every beat and step; flags: BLACK/DARK/WHITE/FLAT frames, SAME view as the shot "
           "before, ERROR / MISSING log lines since the shot before. <a href='SUMMARY.md'>SUMMARY.md</a> "
           "<a href='FINDINGS.md'>FINDINGS.md</a></div><table><tr><th>run</th><th>completed</th><th>game time</th>"
           "<th>beats</th><th>steps</th><th>errors</th><th>shots</th><th>flags</th><th>end</th></tr>"]
    for name, r, n, flags in rows:
        fl = ', '.join(f"{k} {v}" for k, v in sorted(flags.items()))
        out.append(f"<tr><td><a href='{name}/index.html'>{name}</a></td><td>{'YES' if r.get('completed') else 'no'}</td>"
                   f"<td>{clock(int(r.get('game_seconds', 0) * 30))}</td><td>{r.get('beats_fired', '?')}/{r.get('beats_expected', '?')}</td>"
                   f"<td>{r.get('steps', '?')}</td><td>{r.get('errors', '?')}</td><td>{n}</td><td>{fl}</td>"
                   f"<td>{html.escape(r.get('end', ''))}</td></tr>")
    out.append("</table>")
    open(os.path.join(out_dir, 'index.html'), 'w').write('\n'.join(out))


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == '--index':
        write_index(sys.argv[2])
        return
    run_dir, mission, mode = sys.argv[1], sys.argv[2], sys.argv[3]
    run_sheet(run_dir, mission, mode, '--keep-bmp' in sys.argv)


if __name__ == '__main__':
    main()
