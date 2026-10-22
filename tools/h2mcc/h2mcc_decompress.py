"""An MCC (PC) Halo 2 map, version 13, decompressed: its header (0x380
bytes, kept as it is) and then its chunks, each a 2-byte zlib header and a
raw deflate stream of 0x40000 bytes, listed (compressed size, offset) by
the chunk table at header+0x310 (count at +0x314). Reference for
h2_cache.c's MCC path; the format from reading the owner's files with
Assembly's description (Blamite SecondGenSaberZLib) as a guide."""
import struct
import sys
import zlib


def decompress(path):
    d = open(path, 'rb').read()
    u = lambda o: struct.unpack_from('<I', d, o)[0]
    assert d[:4] == b'daeh' and u(4) == 13
    header_size = 0x380
    table, count = u(0x310), u(0x314)
    out = bytearray(d[:header_size])
    for i in range(count):
        size, off = struct.unpack_from('<ii', d, table + 8 * i)
        out += zlib.decompress(d[off + 2:off + size], -15)
    return bytes(out)


if __name__ == '__main__':
    data = decompress(sys.argv[1])
    open(sys.argv[2], 'wb').write(data)
    print(len(data))
