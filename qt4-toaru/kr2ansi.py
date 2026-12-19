#!/usr/bin/env python3
# kr2ansi.py IN OUT - the function definitions of the old style of C (zlib 1.2.3:
#     int ZEXPORT deflateInit_(strm, level, version, stream_size)
#         z_streamp strm;
#         int level; ...
#     { )
# rewritten with the types in the parameter list, which cmm reads. The lines keep their numbers.
import re, sys

def convert(text):
    pat = re.compile(r'\(([A-Za-z_][\w\s,]*)\)[ \t]*\n((?:[ \t]*[A-Za-z_][^;{}()\n]*;[^\n]*\n)+)[ \t]*\{')
    def one(m):
        names = [n.strip() for n in m.group(1).split(',')]
        types = {}
        for line in m.group(2).split('\n'):
            line = re.sub(r'/\*.*?\*/', '', line).strip()
            if not line: continue
            if not line.endswith(';'): return m.group(0)
            parts = [p.strip() for p in line[:-1].split(',')]
            mm = re.match(r'^(.*?\w)\s*(\**\s*\w+\s*(?:\[[^\]]*\])*)$', parts[0])
            if not mm: return m.group(0)
            base = mm.group(1)
            for d in [mm.group(2)] + parts[1:]:
                nm = re.search(r'(\w+)\s*(?:\[[^\]]*\])*$', d)
                if not nm: return m.group(0)
                types[nm.group(1)] = base + ' ' + d.strip()
        if any(n not in types for n in names): return m.group(0)
        # (the declarations become empty lines: the numbers of the lines stay)
        return '(' + ', '.join(types[n] for n in names) + ')\n' + '\n' * (m.group(2).count('\n')) + '{'
    return pat.sub(one, text)

def inline_tables(text, directory):
    # trees.c: #include "trees.h" defines the tables _dist_code and _length_code, which
    # deflate.c uses - a part of the source itself (cmm makes the data of an array of a header
    # only where it is used)
    def one(m):
        return open(os.path.join(directory, m.group(1)), encoding='latin-1').read()
    return re.sub(r'^#[ \t]*include[ \t]*"(trees\.h)"[ \t]*$', one, text, flags=re.M)

if __name__ == '__main__':
    import os
    text = open(sys.argv[1], encoding='latin-1').read()
    open(sys.argv[2], 'w').write(inline_tables(convert(text), os.path.dirname(sys.argv[1])))
