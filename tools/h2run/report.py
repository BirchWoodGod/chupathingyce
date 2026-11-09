#!/usr/bin/env python3
"""report.py OUT: OUT/SUMMARY.md from every OUT/<mission>[-vita|-real]/result.json (timeline.py)."""
import json
import os
import sys

ORDER = ['00a_introduction', '01a_tutorial', '01b_spacestation', '03a_oldmombasa', '03b_newmombasa', '04a_gasgiant',
         '04b_floodlab', '05a_deltaapproach', '05b_deltatowers', '06a_sentinelwalls', '06b_floodzone', '07a_highcharity',
         '07b_forerunnership', '08a_deltacliffs', '08b_deltacontrol',
         'a10', 'a30', 'a50', 'b30', 'b40', 'c10', 'c20', 'c40', 'd20', 'd40']


def main():
    out = sys.argv[1]
    rows = []
    for d in sorted(os.listdir(out)):
        p = os.path.join(out, d, 'result.json')
        if os.path.exists(p):
            r = json.load(open(p))
            r['dir'] = d
            rows.append(r)
    # (OUT/before/<dir>/result.json: an earlier build's run, for a before/after column)
    before = {}
    for d in os.listdir(os.path.join(out, 'before')) if os.path.isdir(os.path.join(out, 'before')) else []:
        p = os.path.join(out, 'before', d, 'result.json')
        if os.path.exists(p):
            before[d] = json.load(open(p))
    rank = {m: i for i, m in enumerate(ORDER)}
    rows.sort(key=lambda r: (r['mode'], rank.get(r['mission'], 99), r['dir']))
    rows = [r for r in rows if r['dir'] != 'smoke']
    lines = ["# Campaign auto-run (Halo 2 + Halo CE): summary", "",
             "tools/h2run.sh (feat/h2-campaign-autorun). Per mission: <dir>/timeline.txt, divergence.txt, shots/, run.log.",
             "beats = the expected walk's unconditional beats (scripts woken, squads placed, BSPs, segments, titles, music, "
             "the win) that fired. missing = the engine's missing-thing log lines (kinds). steps/assists = the harness's "
             "own moves (fast: a fight or a move every 7.5 s; real: a move only after 45 s with no beat).", ""]
    for mode in ('fast', 'real'):
        rs = [r for r in rows if r['mode'] == mode]
        if not rs:
            continue
        lines += [f"## {mode.upper()}", "",
                  "| mission | before | completed | game time | wall | beats | deaths | reverts | errors | missing | stand-ins | "
                  "steps/assists | kills | missing beats | out of order | too soon | end |",
                  "|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|"]
        for r in rs:
            g = r['game_seconds']
            b = before.get(r['dir'])
            was = (f"{'YES' if b['completed'] else 'no'} {int(b['game_seconds'] // 60)}:{int(b['game_seconds'] % 60):02d} "
                   f"{b['beats_fired']}/{b['beats_expected']}") if b else '-'
            lines.append(f"| {r['dir']} | {was} | {'YES' if r['completed'] else 'no'} | {int(g // 60)}:{g % 60:04.1f} | "
                         f"{r['wall_seconds']:.0f} s | {r['beats_fired']}/{r['beats_expected']} | {r['deaths']} | "
                         f"{r['reverts']} | {r['errors']} | {r['missing']} | {r['stand_ins']} | "
                         f"{r['steps'] if mode == 'fast' else r['assists']} | {r['kills']} | {r['missing_beats']}"
                         f"{' (+' + str(r['unreached']) + ' unreached)' if r['unreached'] else ''} | {r['out_of_order']} | "
                         f"{r['too_soon']} | {r['end']} |")
        lines.append("")
    lines += ["## Top divergences per mission", ""]
    for r in rows:
        if r.get('top'):
            lines.append(f"- **{r['dir']}** ({r['mode']}):")
            lines += [f"  - {t.strip()}" for t in r['top']]
    # (OUT/FINDINGS.md, written by hand: read-out of the runs, kept on top)
    findings = os.path.join(out, 'FINDINGS.md')
    if os.path.exists(findings):
        lines[5:5] = open(findings).read().rstrip('\n').split('\n') + ['']
    with open(os.path.join(out, 'SUMMARY.md'), 'w') as f:
        f.write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
