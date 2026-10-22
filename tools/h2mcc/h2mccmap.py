"""Read-only reader for an MCC Halo 2 map (version 13), decompressed in
memory: the h2map.py interface (tags, names, blocks, references,
structures) over MCC's container. Reference for h2_cache.c."""
import struct
import sys
import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from h2mcc_decompress import decompress


class H2MCCMap:
    def __init__(self, path):
        self.path = path
        d = self.d = decompress(path)
        u = lambda o: struct.unpack_from('<I', d, o)[0]
        self.u = u
        self.meta_offset, self.meta_size = u(0x10 - 4 + 4), 0
        self.index_offset = u(0x10 - 0x10 + 0x0) if False else None
        # (U1 layout: 0x10 tag data offset? no: see below)
        self.tag_data_offset = u(0x2D4)
        self.tag_data_size = u(0x2D8)
        self.mask = u(0x2D0)
        self.index = u(0x10)
        self.raw_table, self.raw_size = u(0x2F0), u(0x2F4)
        self.name_count, self.name_data, self.name_size, self.name_index = u(0x20), u(0x24), u(0x28), u(0x2C)
        self.str_count, self.str_data, self.str_size, self.str_index = u(0x30), u(0x34), u(0x38), u(0x3C)
        io = self.index
        groups, ngroups, tags, self.scenario_h, self.globals_h, _, count, sig = struct.unpack_from('<8I', d, io)
        assert sig == 0x74616773, hex(sig)
        self.tags = []
        for i in range(count):
            g, h, a, s = struct.unpack_from('<4I', d, io + tags + 16 * i)
            no = struct.unpack_from('<i', d, self.name_index + 4 * i)[0] if i < self.name_count else -1
            name = d[self.name_data + no:d.index(b'\0', self.name_data + no)].decode('latin1') if no >= 0 else ''
            self.tags.append(dict(index=i, group=g.to_bytes(4, 'big').decode('latin1'), handle=h, addr=a, size=s, name=name))
        self.by_handle = {t['handle']: t for t in self.tags}

    def file_of(self, addr):
        return addr - self.mask + self.index

    def at(self, addr, fmt):
        return struct.unpack_from('<' + fmt, self.d, self.file_of(addr))

    def u32(self, a): return self.at(a, 'I')[0]
    def s16(self, a): return self.at(a, 'h')[0]

    def block(self, addr):
        return self.at(addr, 'iI')

    def ref(self, addr):
        g, h = self.at(addr, '4sI')
        return None if h == 0xFFFFFFFF else self.by_handle.get(h)

    def find(self, group, name=None):
        return [t for t in self.tags if t['group'] == group and (name is None or name in t['name'])]
