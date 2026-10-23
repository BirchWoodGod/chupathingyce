#!/usr/bin/env python3
"""Reference decodes of Halo 2 (MCC) sound permutations, for port/vita/tests/h2_sound_test.c.

usage: h2_sound_reference.py <maps folder> <out folder> <sound name>...

Each sound (an exact tag name, e.g. sound\\weapons\\smg\\fire) is read from
zanzibar.map or shared.map (the map's own sound gestalt, the 'ugh!' tag), its
chunks from sounds_neutral.dat (or a language's dat for dialogue), and every
permutation written as <out>/<name with \\ as _>.<n>.pcm: 16-bit little-endian
mono at the sound's own rate (a stereo one's channels averaged, (L + R) / 2 in
integer arithmetic rounded toward zero, as h2_sound_codec.c mixes them) with
the dat's name and the first chunk's offset in <out>/index.txt. Opus is decoded
with the system's libopus (ctypes), Xbox ADPCM as the game's mixer does
(dsound_sdl.c: the block's header sample, then 63 nibbles). The player's own
files are read; nothing is written but under <out>.
"""
import ctypes
import mmap
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from h2mccmap import H2MCCMap  # noqa: E402

STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
        107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
        876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
        4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350,
        22385, 24623, 27086, 29794, 32767]
INDEX = [-1, -1, -1, -1, 2, 4, 6, 8]
# codec -> (kind, channels, rate)
CODEC = {0: ('adpcm', 1, 44100), 1: ('adpcm', 2, 44100), 2: ('adpcm', 2, 44100), 3: ('opus', 2, 48000),
         4: ('adpcm', 1, 22050), 6: ('opus', 1, 48000), 7: ('opus', 2, 48000)}
DATS = ['neutral', 'en', 'sp', 'de', 'fr', 'it']


def load_opus():
    for name in ('libopus.so.0', 'libopus.so'):
        try:
            lib = ctypes.CDLL(name)
            lib.opus_decoder_create.restype = ctypes.c_void_p
            lib.opus_decoder_create.argtypes = [ctypes.c_int32, ctypes.c_int, ctypes.POINTER(ctypes.c_int)]
            lib.opus_decode.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int32, ctypes.c_void_p, ctypes.c_int,
                                        ctypes.c_int]
            lib.opus_decoder_destroy.argtypes = [ctypes.c_void_p]
            return lib
        except OSError:
            continue
    return None


def adpcm_block(block, channels, out):
    for c in range(channels):
        pred, index = struct.unpack_from('<hB', block, 4 * c)
        index = min(index, 88)
        samples = [pred]
        for group in range(8):
            word = struct.unpack_from('<I', block, 4 * channels + (group * channels + c) * 4)[0]
            for n in range(8):
                if group * 8 + n + 1 >= 64:
                    break
                nibble = (word >> (4 * n)) & 15
                step = STEP[index]
                diff = step >> 3
                if nibble & 1:
                    diff += step >> 2
                if nibble & 2:
                    diff += step >> 1
                if nibble & 4:
                    diff += step
                if nibble & 8:
                    diff = -diff
                pred = max(-32768, min(32767, pred + diff))
                index = max(0, min(88, index + INDEX[nibble & 7]))
                samples.append(pred)
        out[c].extend(samples[:64])


def mixdown(channels, data):
    if channels == 1:
        return data[0]
    return [int((a + b) / 2) for a, b in zip(data[0], data[1])]


def plausible(mm, kind, channels, off, size):
    if off + size > len(mm):
        return False
    if kind == 'adpcm':
        bs = 36 * channels
        for k in range(min(16, size // bs)):
            for c in range(channels):
                h = mm[off + k * bs + 4 * c: off + k * bs + 4 * c + 4]
                if h[2] > 88 or h[3] != 0:
                    return False
        return size >= bs
    p, end, n = off, off + size, 0
    while p < end and n < 24:
        if p + 3 > end:
            return False
        length = struct.unpack_from('<H', mm, p)[0]
        last = length >= 0x8000
        if last:
            length = 65536 - length
        if not length or p + 2 + length > end or (mm[p + 2] & 0xF8) != 0xE8:
            return False
        p += 2 + length
        n += 1
        if last:
            return True
    return True


def main():
    maps, out = sys.argv[1], sys.argv[2]
    names = sys.argv[3:]
    os.makedirs(out, exist_ok=True)
    opus = load_opus()
    caches = {}
    for m in ('zanzibar', 'shared'):
        path = os.path.join(maps, m + '.map')
        if os.path.exists(path):
            caches[m] = H2MCCMap(path)
    dats = {}
    for d in DATS:
        path = os.path.join(maps, 'sounds_%s.dat' % d)
        if os.path.exists(path):
            f = open(path, 'rb')
            dats[d] = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    index = open(os.path.join(out, 'index.txt'), 'w')
    for name in names:
        found = None
        for m, mp in caches.items():
            for t in mp.tags:
                if t['group'] == 'snd!' and t['name'] == name and t['addr'] and t['size']:
                    found = (m, mp, t)
                    break
            if found:
                break
        if not found:
            print('not found: ' + name)
            continue
        m, mp, t = found
        d = mp.d
        fo = mp.file_of(t['addr'])
        codec = d[fo + 3]
        first_range, range_count = struct.unpack_from('<hb', d, fo + 8)
        g = [x for x in mp.tags if x['group'] == 'ugh!' and x['addr']][0]
        gf = mp.file_of(g['addr'])
        blocks = [struct.unpack_from('<II', d, gf + 8 * i) for i in range(15)]
        ranges = mp.file_of(blocks[5][1])
        perms = mp.file_of(blocks[6][1])
        lists = mp.file_of(blocks[12][1])
        chunk_count, chunk_addr = struct.unpack_from('<II', d, lists)
        chunks = mp.file_of(chunk_addr)
        kind, channels, rate = CODEC[codec]
        safe = name.replace('\\', '_')
        n = 0
        for r in range(range_count):
            rec = struct.unpack_from('<6h', d, ranges + 12 * (first_range + r))
            for p in range(rec[4], rec[4] + rec[5]):
                _, _, _, record = struct.unpack_from('<IIII', d, perms + 16 * p)
                decoded, first, count = struct.unpack_from('<IHH', d, mp.file_of(record))
                chunk_list = [struct.unpack_from('<IIII', d, chunks + 16 * (first + j)) for j in range(count)]
                dat = None
                for label in DATS:
                    mm = dats.get(label)
                    if mm and plausible(mm, kind, channels, chunk_list[0][0], chunk_list[0][1] & 0x1fffffff):
                        dat = label
                        break
                if dat is None:
                    print('no dat: %s permutation %d' % (name, p))
                    continue
                mm = dats[dat]
                pcm = [[] for _ in range(channels)]
                for w0, w1, _, _ in chunk_list:
                    size = w1 & 0x1fffffff
                    if kind == 'opus':
                        if opus is None:
                            raise SystemExit('libopus is needed for the Opus references')
                        err = ctypes.c_int(0)
                        dec = opus.opus_decoder_create(48000, channels, ctypes.byref(err))
                        buf = (ctypes.c_int16 * (5760 * channels))()
                        at = w0
                        while at < w0 + size:
                            length = struct.unpack_from('<H', mm, at)[0]
                            last = length >= 0x8000
                            if last:
                                length = 65536 - length
                            frames = opus.opus_decode(dec, bytes(mm[at + 2:at + 2 + length]), length, buf, 5760, 0)
                            for c in range(channels):
                                pcm[c].extend(buf[c::channels][:frames])
                            at += 2 + length
                            if last:
                                break
                        opus.opus_decoder_destroy(dec)
                    else:
                        bs = 36 * channels
                        for b in range(0, size - bs + 1, bs):
                            adpcm_block(mm[w0 + b:w0 + b + bs], channels, pcm)
                mono = mixdown(channels, pcm)
                with open(os.path.join(out, '%s.%d.pcm' % (safe, n)), 'wb') as f:
                    f.write(struct.pack('<%dh' % len(mono), *mono))
                index.write('%s %d %s %d %d %d %d\n' % (safe, n, dat, chunk_list[0][0], decoded, rate, channels))
                n += 1
        print('%s: %d permutations' % (name, n))
    index.close()


if __name__ == '__main__':
    main()
