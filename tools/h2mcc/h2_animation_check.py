"""Halo 2 (MCC) animation decoding checked against the H2EK's source
animations: the reference for port/linux/game/h2_animation.c.

    python3 h2_animation_check.py <maps folder> <jmad tag name> <source animations folder> [--overlays]

<maps folder> holds the player's MCC shared.map (read only); <source
animations folder> the H2EK's data\\...\\animations (JMA/JMM/JMO/JMR files,
from the player's own H2EK.7z). For each animation of the graph with a
source file of the same name, the decoded frames are compared with the
source's: base animations frame for frame (the source has one frame more,
its last), replacements and overlays from the source's second frame (its
first is the base pose); overlays as the change from that base pose (Halo
2's: frame = base x change). The source files' rotations are in the
object's space (each node's local one is its parent's conjugate times it),
their translations in hundredths. Codec 3 and 8 animations match exactly;
keyframed ones at their keys (the shipped animations were sometimes edited
after these sources were saved).

What the data is (MCC's, as h2_animation.h says): an animation entry (0x60
bytes) has its data at 0x28 (size, address); dd (0x36) bytes of static
codec, the animated codec (0x3C bytes), the static and animated node flags
(0x30, 0x31 bytes), the movement (0x32 bytes)."""
import math
import os
import struct
import sys
import glob

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from h2mccmap import H2MCCMap


def q8(d, o):
    return [x / 32767.0 for x in struct.unpack_from('<4h', d, o)]


def nlerp(a, b, t):
    if sum(x * y for x, y in zip(a, b)) < 0:
        b = [-x for x in b]
    q = [x + (y - x) * t for x, y in zip(a, b)]
    m = math.sqrt(sum(x * x for x in q)) or 1.0
    return [x / m for x in q]


def lerp(a, b, t):
    if isinstance(a, float):
        return a + (b - a) * t
    return [x + (y - x) * t for x, y in zip(a, b)]


def decode_codec(d, base, frames):
    c, nr, nt, ns = d[base], d[base + 1], d[base + 2], d[base + 3]
    R, T, S = [], [], []
    if c in (1, 3, 8):
        toff, soff = struct.unpack_from('<2i', d, base + 12)
        qs = 16 if c == 8 else 8
        n = 1 if c == 1 else frames
        for i in range(nr):
            R.append([list(struct.unpack_from('<4f', d, base + 32 + (i * n + f) * qs)) if c == 8 else
                q8(d, base + 32 + (i * n + f) * qs) for f in range(n)])
        for i in range(nt):
            T.append([list(struct.unpack_from('<3f', d, base + toff + (i * n + f) * 12)) for f in range(n)])
        for i in range(ns):
            S.append([struct.unpack_from('<f', d, base + soff + (i * n + f) * 4)[0] for f in range(n)])
        if c == 1:
            R = [r * frames for r in R]
            T = [t * frames for t in T]
            S = [x * frames for x in S]
        return c, R, T, S
    if c in (4, 5, 6, 7):
        tdef, sdef, rki, tki, ski, rdat, tdat, sdat = struct.unpack_from('<8i', d, base + 12)
        ks = 1 if c in (4, 6) else 2

        def channel(defoff, kioff, datoff, size, read, interp, count):
            out = []
            for i in range(count):
                v, = struct.unpack_from('<I', d, base + defoff + 4 * i)
                cnt, off = v & 0xfff, v >> 12
                if ks == 1:
                    idx = list(d[base + kioff + off: base + kioff + off + cnt])
                else:
                    idx = list(struct.unpack_from('<%dH' % cnt, d, base + kioff + 2 * off))
                vals = [read(base + datoff + size * (off + k)) for k in range(cnt)]
                fr = []
                for f in range(frames):
                    if f <= idx[0]:
                        fr.append(vals[0])
                        continue
                    for k in range(len(idx) - 1):
                        if idx[k] <= f <= idx[k + 1]:
                            fr.append(interp(vals[k], vals[k + 1], (f - idx[k]) / (idx[k + 1] - idx[k])))
                            break
                    else:
                        fr.append(vals[-1])
                out.append(fr)
            return out
        R = channel(48, rki, rdat, 8, lambda o: q8(d, o), nlerp, nr)
        T = channel(tdef, tki, tdat, 12, lambda o: list(struct.unpack_from('<3f', d, o)), lerp, nt)
        S = channel(sdef, ski, sdat, 4, lambda o: struct.unpack_from('<f', d, o)[0], lerp, ns)
        return c, R, T, S
    raise ValueError('codec %d' % c)


def flag_nodes(d, o, nodes):
    w = struct.unpack_from('<2I', d, o)
    return [i for i in range(nodes) if (w[i // 32] >> (i % 32)) & 1]


class Graph:
    def __init__(self, m, name):
        self.m = m
        tags = [t for t in m.tags if t['group'] == 'jmad' and t['name'] == name]
        if not tags:
            raise SystemExit('no jmad %s' % name)
        a = self.a = tags[0]['addr']
        nn, nodes = self.block(a + 0x0C)
        self.nodes = [self.sid(self.at(nodes + 0x20 * i, 'I')[0]) for i in range(nn)]
        self.parents = [self.at(nodes + 0x20 * i + 8, 'h')[0] for i in range(nn)]
        self.count, self.an = self.block(a + 0x2C)
        self.names = [self.sid(self.at(self.an + 0x60 * i, 'I')[0]) for i in range(self.count)]

    def off(self, a):
        return (a - self.m.mask + self.m.index) & 0xffffffff

    def at(self, a, fmt):
        return struct.unpack_from('<' + fmt, self.m.d, self.off(a))

    def block(self, a):
        return self.at(a, 'iI')

    def sid(self, v):
        m = self.m
        i = v & 0xffffff
        o = struct.unpack_from('<i', m.d, m.str_index + 4 * i)[0]
        return m.d[m.str_data + o:m.d.index(b'\0', m.str_data + o)].decode('latin1')

    def decode(self, i):
        e = self.an + 0x60 * i
        sz, ad = self.at(e + 0x28, 'II')
        typ = self.at(e + 0x10, 'B')[0]
        fc, = self.at(e + 0x14, 'h')
        sf, af, mv, pill, dd = self.at(e + 0x30, 'BBhhh')
        comp, = self.at(e + 0x3c, 'I')
        d = self.m.d[self.off(ad):self.off(ad) + sz]
        n = len(self.nodes)
        out = [[[None, None, None] for _ in range(n)] for _ in range(fc)]
        codecs = []
        for base, flags in ([(0, dd + comp)] if dd else []) + [(dd, dd + comp + sf)]:
            c, R, T, S = decode_codec(d, base, fc)
            codecs.append(c)
            for k, node in enumerate(flag_nodes(d, flags, n)):
                for f in range(fc):
                    out[f][node][0] = R[k][f]
            for k, node in enumerate(flag_nodes(d, flags + 8, n)):
                for f in range(fc):
                    out[f][node][1] = T[k][f]
            for k, node in enumerate(flag_nodes(d, flags + 16, n)):
                for f in range(fc):
                    out[f][node][2] = S[k][f]
        return out, codecs, fc, typ


def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return [aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
        aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz]


def conj(q):
    return [-q[0], -q[1], -q[2], q[3]]


def read_source(path):
    lines = [x.strip() for x in open(path, encoding='latin1').read().split('\n') if x.strip()]
    version, frames, actors = int(lines[0]), int(lines[2]), int(lines[4])
    p = 5 + actors
    count = int(lines[p])
    p += 1
    names, parents = [], []
    for i in range(count):
        names.append(lines[p])
        parents.append(int(lines[p + 1]))
        p += 2 if version >= 16394 else 3
    data = []
    for f in range(frames):
        frame = []
        for i in range(count):
            frame.append(([float(x) for x in lines[p + 1].split()], [float(x) for x in lines[p].split()]))
            p += 3
        data.append(frame)
    return names, parents, data


def main():
    if len(sys.argv) < 4:
        print(__doc__)
        return 1
    m = H2MCCMap(os.path.join(sys.argv[1], 'shared.map'))
    g = Graph(m, sys.argv[2])
    exact = [0, 0]
    for i, name in enumerate(g.names):
        stem = name.replace(':', ' ').replace('_', '-')
        files = glob.glob(os.path.join(sys.argv[3], stem + '.jm*')) + glob.glob(os.path.join(sys.argv[3], stem + '.JM*'))
        if not files:
            continue
        out, codecs, fc, typ = g.decode(i)
        names, parents, data = read_source(files[0])
        index = {n[2:] if n.startswith('b_') else n: k for k, n in enumerate(names)}

        def local(f, k):
            q = data[f][k][0]
            return qmul(conj(data[f][parents[k]][0]), q) if parents[k] >= 0 else q
        first = 0 if typ == 0 else 1
        worst = 0.0
        for f in range(fc):
            for node, node_name in enumerate(g.nodes):
                k = index.get(node_name)
                # (the root's yaw and travel are the movement's, taken out of it)
                if k is None or node_name == 'pelvis' or out[f][node][0] is None or f + first >= len(data):
                    continue
                q = local(f + first, k)
                if typ == 1:
                    q = qmul(conj(local(0, k)), q)
                dq = out[f][node][0]
                e = min(sum((a - b) ** 2 for a, b in zip(q, dq)), sum((a + b) ** 2 for a, b in zip(q, dq))) ** 0.5
                worst = max(worst, e)
        if codecs[-1] in (3, 8):
            exact[worst < 0.001] += 1
        print('%-44s codecs %-8s type %d frames %3d  rotation off at most %.4f' % (name, codecs, typ, fc, worst))
    print('the uncompressed codecs (3, 8): %d of %d within 0.001 of their sources' % (exact[1], exact[0] + exact[1]))
    return 0


if __name__ == '__main__':
    sys.exit(main())
