#!/usr/bin/env python3
"""tagdump_table.py: make port/linux/game/h2_tag_dump_table.inc from tools/h2/tagdump_spec.tsv.

The spec lists, one row a field, what this port's Halo 2 readers read:
    group  block_path  element_size  offset  kind  kit_field_name  source  note
group is the tag group's four characters (scnr, char, bipd...), block_path the
H2EK block path from the tag root ("" = root, "squads/starting locations"),
element_size the element size the reader uses for that block (hex; "-" at the
root), offset the element-relative offset read (hex), kind one of the kinds in
h2_tag_dump.c, kit_field_name the H2EK field name (a "?" prefix: unknown),
source the reader's file:line. A block itself is a row of kind "block" whose
name is the last part of its children's block_path. Lines starting with # are
comments. Run from the tree's root: python3 tools/h2/tagdump_table.py
"""
import sys, os, collections

KINDS = ("s8 u8 s16 u16 s32 u32 f32 angle sid ref block p3 v3 bounds abounds rgbf argbf str32 bidx flags8 flags16 "
         "flags32 enum8 enum16 plane quat data euler2 euler3 p2 v2 sbounds fraction").split()

def main():
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    spec = os.path.join(root, 'tools', 'h2', 'tagdump_spec.tsv')
    out = os.path.join(root, 'port', 'linux', 'game', 'h2_tag_dump_table.inc')
    rows = []
    for ln, line in enumerate(open(spec, encoding='utf-8'), 1):
        line = line.rstrip('\n')
        if not line.strip() or line.startswith('#'):
            continue
        parts = line.split('\t')
        if len(parts) < 7:
            sys.exit('%s:%d: %d columns' % (spec, ln, len(parts)))
        group, path, esize, off, kind, name, source = [p.strip() for p in parts[:7]]
        note = parts[7].strip() if len(parts) > 7 else ''
        if kind not in KINDS:
            sys.exit('%s:%d: unknown kind %s' % (spec, ln, kind))
        if len(group) != 4:
            sys.exit('%s:%d: group %r is not 4 characters' % (spec, ln, group))
        rows.append(dict(group=group, path=path, esize=esize, off=int(off, 16), kind=kind, name=name, source=source, note=note, ln=ln))
    # containers: (group, path) -> fields; blocks: (group, path) -> element size
    fields = collections.OrderedDict()
    esizes = {}
    for r in rows:
        key = (r['group'], r['path'])
        fields.setdefault(key, []).append(r)
        if r['path']:
            if r['esize'] in ('', '-'):
                sys.exit('%s:%d: block row without an element size' % (spec, r['ln']))
            e = int(r['esize'], 16)
            if key in esizes and esizes[key] != e:
                sys.exit('%s:%d: element size %#x differs from %#x for %s' % (spec, r['ln'], e, esizes[key], key))
            esizes[key] = e
    # every block field must have children rows (or we still emit an empty block)
    groups = collections.OrderedDict()
    for key in fields:
        groups.setdefault(key[0], None)
    # sort each container's fields by offset, drop duplicate (offset, kind, name)
    for key, lst in fields.items():
        seen = set(); uniq = []
        # (two readers of one field: the row with a kit name, then the one without a "?")
        for r in sorted(lst, key=lambda r: (r['off'], r['kind'] != 'block', r['name'].startswith('?'), '(' in r['name'], r['name'])):
            k = (r['off'], r['kind'])
            if k in seen:
                continue
            seen.add(k); uniq.append(r)
        fields[key] = uniq
    out_fields = []    # (name, off, kind, block index)
    out_blocks = []    # (name, esize, first, count)
    block_index = {}   # (group, path) -> index into out_blocks
    # assign block indexes first (emit in path order so children are known)
    for key in fields:
        if key[1]:
            block_index[key] = len(out_blocks)
            out_blocks.append([key[1].split('/')[-1], esizes[key], 0, 0])
    # blocks referenced by block rows but with no children: an empty block entry
    for key, lst in list(fields.items()):
        for r in lst:
            if r['kind'] == 'block':
                child = (key[0], (key[1] + '/' if key[1] else '') + r['name'])
                if child not in block_index:
                    import re
                    m = re.search(r'element (?:size )?(0x[0-9A-Fa-f]+|\d+)', r['note'])
                    e = int(m.group(1), 0) if m else 8
                    block_index[child] = len(out_blocks)
                    out_blocks.append([r['name'], e, 0, 0])
                    esizes[child] = e
    def emit(key):
        first = len(out_fields)
        for r in fields.get(key, []):
            bi = -1
            if r['kind'] == 'block':
                child = (key[0], (key[1] + '/' if key[1] else '') + r['name'])
                bi = block_index[child]
            out_fields.append((r['name'], r['off'], r['kind'], bi, r['source'], r['note']))
        return first, len(out_fields) - first
    for key, bi in block_index.items():
        first, count = emit(key)
        out_blocks[bi][2] = first; out_blocks[bi][3] = count
    group_rows = []
    for g in groups:
        first, count = emit((g, ''))
        group_rows.append((g, first, count))
    def cstr(s):
        return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
    with open(out, 'w', encoding='utf-8') as f:
        f.write('/* generated by tools/h2/tagdump_table.py from tools/h2/tagdump_spec.tsv: do not edit */\n\n')
        f.write('static struct h2_dump_field const h2_dump_fields[] =\n{\n')
        for name, off, kind, bi, source, note in out_fields:
            f.write('\t{ %s, 0x%X, _k_%s, %d }, /* %s%s */\n' % (cstr(name), off, kind, bi, source, (' ' + note) if note else ''))
        if not out_fields:
            f.write('\t{ "", 0, _k_u8, -1 },\n')
        f.write('};\n\nstatic struct h2_dump_block const h2_dump_blocks[] =\n{\n')
        for name, esize, first, count in out_blocks:
            f.write('\t{ %s, 0x%X, %d, %d },\n' % (cstr(name), esize, first, count))
        if not out_blocks:
            f.write('\t{ "", 8, 0, 0 },\n')
        f.write('};\n\nstatic struct h2_dump_group const h2_dump_groups[] =\n{\n')
        for g, first, count in group_rows:
            tag = "'" + g.replace("\\", "\\\\").replace("'", "\\'") + "'"
            f.write('\t{ %s, %s, %d, %d },\n' % (tag, cstr(g.replace('!', '_')), first, count))
        f.write('};\n')
    print('%s: %d fields, %d blocks, %d groups' % (out, len(out_fields), len(out_blocks), len(group_rows)))

if __name__ == '__main__':
    main()
