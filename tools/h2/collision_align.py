#!/usr/bin/env python3
"""Measure where each Halo 2 instance's collision lies against what the
structure draws: per instance, in one game run.

    collision_align.py MAP.map RUN_DIR

RUN_DIR is a tools/h2/run-level.sh folder from a run with
ENVX="HALO_H2_ALIGN_DUMP=1" and an "@where" command: save/t/h2/align.txt holds
each instance's Halo 2 matrix and its definition's drawn vertices, and the
log's "where ... frame" lines where the game really put each object. The
collision polygons come from the map. Prints one line per instance that is
off and a summary line:
  off       farthest a collision vertex is from where Halo 2's matrix puts it
  drawn     drawn vertices' distance to the live collision: median and 90%
  ideal     the same with the collision on Halo 2's own matrix (what the
            assets themselves differ by: leaves and trim have no collision)
"""
import os
import re
import sys

import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'h2mcc'))
from h2mccmap import H2MCCMap

OFF = 0.02  # world units


def polygons(m, definition):
    """a definition's collision polygons, fanned to triangles"""
    vc, va = m.block(definition + 0xA8)
    sc, sa = m.block(definition + 0x98)
    ec, ea = m.block(definition + 0xA0)
    v = np.array([m.at(va + 16 * i, '3f') for i in range(vc)], dtype=np.float64).reshape(-1, 3)
    edges = [m.at(ea + 12 * i, '6H') for i in range(ec)]
    triangles = []
    for s in range(sc):
        first = m.at(sa + 8 * s + 2, 'H')[0] & 0xFFFF
        e, ring = first, []
        for _ in range(4096):
            start, end, fwd, rev, left, right = edges[e]
            if left == s:
                ring.append(start)
                e = fwd
            else:
                ring.append(end)
                e = rev
            if e == first:
                break
        triangles += [(ring[0], ring[i], ring[i + 1]) for i in range(1, len(ring) - 1)]
    return v, np.array(triangles, dtype=np.int64).reshape(-1, 3)


def distance(points, a, b, c):
    """each point's distance to its nearest triangle (Ericson's closest point)"""
    best = np.full(len(points), np.inf)
    for start in range(0, len(a), 2000):
        A, B, C = a[start:start + 2000], b[start:start + 2000], c[start:start + 2000]
        p = points[:, None, :]
        ab, ac, ap = B - A, C - A, p - A
        d1, d2 = (ab * ap).sum(2), (ac * ap).sum(2)
        bp = p - B
        d3, d4 = (ab * bp).sum(2), (ac * bp).sum(2)
        cp = p - C
        d5, d6 = (ab * cp).sum(2), (ac * cp).sum(2)
        vc, vb, va = d1 * d4 - d3 * d2, d5 * d2 - d1 * d6, d3 * d6 - d5 * d4
        with np.errstate(divide='ignore', invalid='ignore'):
            denominator = va + vb + vc
            v, w = vb / denominator, vc / denominator
            q = A + ab * v[..., None] + ac * w[..., None]
            t = np.clip(d1 / (d1 - d3), 0, 1)
            e1 = A + ab * t[..., None]
            t = np.clip(d2 / (d2 - d6), 0, 1)
            e2 = A + ac * t[..., None]
            t = np.clip((d4 - d3) / ((d4 - d3) + (d5 - d6)), 0, 1)
            e3 = B + (C - B) * t[..., None]
        q = np.where(((vc <= 0) & (d1 >= 0) & (d3 <= 0))[..., None], e1, q)
        q = np.where(((vb <= 0) & (d2 >= 0) & (d6 <= 0))[..., None], e2, q)
        q = np.where(((va <= 0) & (d4 >= d3) & (d5 >= d6))[..., None], e3, q)
        q = np.where(((d1 <= 0) & (d2 <= 0))[..., None], A, q)
        q = np.where(((d3 >= 0) & (d4 <= d3))[..., None], B, q)
        q = np.where(((d6 >= 0) & (d5 <= d6))[..., None], C, q)
        best = np.minimum(best, np.sqrt(((p - q) ** 2).sum(2)).min(1))
    return best


def read_dump(path):
    instances, render = [], {}
    with open(path) as f:
        lines = iter(f)
        for line in lines:
            w = line.split()
            if w[0] == 'I':
                n = [float(x) for x in w[3:]]
                instances.append((int(w[1]), int(w[2]), np.array(n[:9]).reshape(3, 3), np.array(n[9:12]), n[12]))
            elif w[0] == 'D':
                render[int(w[1])] = np.array([[float(x) for x in next(lines).split()] for _ in range(int(w[2]))])
    return instances, render


def read_frames(path):
    frames = []
    pattern = re.compile(r'where ([0-9a-f]+) frame (.*)')
    names = {}
    with open(path, errors='replace') as f:
        for line in f:
            name = re.search(r'where ([0-9a-f]+) (\S.*) at ', line)
            if name:
                names[name.group(1)] = name.group(2)
            match = pattern.search(line)
            if match:
                n = [float(x) for x in match.group(2).split()]
                frames.append((names.get(match.group(1), '?'), np.array(n[:3]), np.array(n[3:6]), np.array(n[6:9]), n[9]))
    return frames


def main():
    m = H2MCCMap(sys.argv[1])
    instances, render = read_dump(os.path.join(sys.argv[2], 'save', 't', 'h2', 'align.txt'))
    frames = read_frames(os.path.join(sys.argv[2], 'run.log'))
    sbsp = m.find('sbsp')[0]['addr']
    _, definitions = m.block(sbsp + 0x138)
    collision = {}
    total = placed = off = 0
    worst = 0.0
    drawn50 = []
    ideal50 = []
    rng = np.random.default_rng(1)
    for index, definition, rotation, position, scale in instances:
        address = definitions + 0xC8 * definition
        if definition not in collision:
            collision[definition] = polygons(m, address)
        v, triangles = collision[definition]
        if not len(triangles):
            continue
        total += 1
        # (instances may share a position: the nearest in place, then in turn)
        near = [f for f in frames if np.linalg.norm(f[1] - position) <= 0.01]
        best = max(near, key=lambda f: f[2] @ rotation[0] + f[3] @ rotation[2], default=None)
        if best is None:
            print(f'{index:4d} def {definition:3d} at {position.round(2)}: NOT PLACED ({len(triangles)} triangles of collision)')
            continue
        placed += 1
        forward, up = best[2], best[3]
        live = np.array([forward, np.cross(up, forward), up])
        drawn = render[definition]
        if len(drawn) > 500:
            drawn = drawn[rng.choice(len(drawn), 500, replace=False)]
        # (both in the instance's world)
        world = drawn @ rotation + position
        a, b, c = (v[triangles[:, k]] for k in range(3))
        ideal = distance(world, a @ rotation + position, b @ rotation + position, c @ rotation + position)
        now = distance(world, a @ live + best[1], b @ live + best[1], c @ live + best[1])
        moved = float(np.sqrt((((v @ rotation + position) - (v @ live + best[1])) ** 2).sum(1)).max())
        worst = max(worst, moved)
        drawn50.append(np.median(now))
        ideal50.append(np.median(ideal))
        if moved > OFF:
            off += 1
            print(f'{index:4d} def {definition:3d} at {position.round(2)}: off {moved:7.3f} wu; '
                  f'drawn {np.median(now):6.3f} / {np.percentile(now, 90):6.3f}; ideal {np.median(ideal):6.3f} / {np.percentile(ideal, 90):6.3f}')
    print(f'SUMMARY {os.path.basename(sys.argv[1])[:-4]}: {total} instances with collision, {placed} placed, {off} off > {OFF} wu, '
          f'worst {worst:.3f} wu, median drawn-to-collision {np.median(drawn50 or [0]):.3f} (ideal {np.median(ideal50 or [0]):.3f})')


main()
