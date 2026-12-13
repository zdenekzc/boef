# qview-classes.py - the classes of Qt that qview names (and the classes named in their headers)
# with the state of the sources of Qt 4.4.3 that define their methods:
#   census (_output/qt4/cmm-census.txt: the source is compiled by cmm) and the mixed build
#   (cmm-mix.txt: its object of cmm runs in hello4 in place of the object of g++).
# python3 qt4/qview-classes.py  =>  _output/qt4/qview-classes.md
import re, os, glob, sys
TOP = '/abc/boef'
SRC = TOP + '/_library/qt4-cmm/src'
census = {}
for line in open(TOP + '/_output/qt4/cmm-census.txt'):
    m = re.match(r'(OK|FAIL)\s+(\S+)\s+(.*)', line)
    if m: census[m.group(2)] = (m.group(1), m.group(3).strip())
mix = set(l.strip() for l in open(TOP + '/qt4/cmm-mix.txt') if l.strip() and not l.startswith('#'))
# class -> sources that define its methods (sources of the reference build only)
defs = {}
for src in census:
    try: text = open(SRC + '/' + src, errors='replace').read()
    except OSError: continue
    # sources included into this one (qstring.cpp includes qchar.cpp)
    for inc in re.findall(r'^#\s*include\s+"(q\w+\.cpp)"', text, re.M):
        try: text += open(os.path.dirname(SRC + '/' + src) + '/' + inc, errors='replace').read()
        except OSError: pass
    for c in set(re.findall(r'^(?![ \t])[^\n;{}()#/=]*?\b(Q[A-Za-z0-9_]+)::~?\w+\s*\(', text, re.M)):
        defs.setdefault(c, set()).add(src)
# classes declared in the headers of QtCore and QtGui (also templates and header-only classes)
decl = {}
for h in glob.glob(SRC + '/corelib/*/*.h') + glob.glob(SRC + '/gui/*/*.h'):
    text = open(h, errors='replace').read()
    for c in re.findall(r'^\s*(?:template\s*<[^>]*>\s*)?(?:class|struct)\s+(?:Q_\w+\s+)?(Q[A-Za-z0-9_]+)\b[^;]*?$', text, re.M):
        decl.setdefault(c, h[len(SRC) + 1:])
other = {}
QT = os.path.dirname(SRC)
for root in (SRC, QT + '/tools'):
    for d, dirs, files in os.walk(root):
        if '/corelib' in d or '/gui' in d or '/3rdparty' in d: continue
        for f in files:
            if not f.endswith('.h'): continue
            text = open(d + '/' + f, errors='replace').read()
            for c in re.findall(r'^\s*(?:class|struct)\s+(?:Q\w*_\w+\s+)?(Q[A-Za-z0-9_]+)\b[^;]*?$', text, re.M):
                other.setdefault(c, d[len(QT) + 1:].split('/')[1])
def names(paths):
    found = {}
    for p in paths:
        text = open(p, errors='replace').read()
        text = re.sub(r'//[^\n]*|/\*.*?\*/', ' ', text, flags=re.S)
        text = re.sub(r'"(?:\\.|[^"\\\n])*"', '""', text)
        for c in re.findall(r'\bQ[A-Z][A-Za-z0-9]+\b', text): found[c] = found.get(c, 0) + 1
    return found
def state(c):
    if c in defs:
        srcs = sorted(defs[c])
        ok = [s for s in srcs if census[s][0] == 'OK']
        inmix = [s for s in srcs if s in mix]
        if len(ok) == len(srcs):
            st = 'ano' if len(inmix) == len(srcs) else 'prelozi, mix ne'
        elif ok: st = 'castecne'
        else: st = 'ne'
        why = '; '.join(os.path.basename(s) + ': ' + re.sub(r'^\S+:\d+:\d+: ', '', census[s][1]).replace('error: ', '').replace(' [cmm]', '')[:70] for s in srcs if census[s][0] != 'OK')
        return st, ', '.join(os.path.basename(s) for s in srcs), why
    if c in decl: return 'hlavicka', decl[c], ''
    if c in other: return 'jiny modul', other[c], ''
    return 'neni v Qt 4.4.3', '', ''
if __name__ == '__main__':
    lvl1 = names(glob.glob(TOP + '/qview/*.cc') + glob.glob(TOP + '/qview/*.h'))
    lvl1 = {c: n for c, n in lvl1.items() if not c.isupper()}
    # second level: classes named in the headers of the classes of the first level
    hdrs = set()
    for c in lvl1:
        if c in decl: hdrs.add(SRC + '/' + decl[c])
    lvl2 = {c: n for c, n in names(sorted(hdrs)).items() if c not in lvl1 and (c in defs or c in decl) and not c.endswith('Private')}
    def row(c, v):
        return '| %s | %s | %s | %s |' % (c, v[1], v[2], v[3])
    lines = ['# Classes of Qt used by qview and their state in cmm', '',
             'Made by `qt4/qview-classes.py` from the census and the mixed build of Qt 4.4.3.', '',
             'State: **ano** - all sources of the class are compiled by cmm and their objects run in the',
             'mixed build; **prelozi, mix ne** - compiled, but the object does not link or run alone;',
             '**castecne** - some of its sources are compiled; **ne** - not compiled; **hlavicka** - no source',
             '(template or inline class); **jiny modul** - not in QtCore / QtGui; **neni v Qt 4.4.3**.', '']
    for title, table in (('Classes named in qview', lvl1), ('Classes named in the headers of those classes', lvl2)):
        rows = {c: (n,) + state(c) for c, n in table.items()}
        cnt = {}
        for v in rows.values(): cnt[v[1]] = cnt.get(v[1], 0) + 1
        lines += ['## ' + title, '', '%d classes: ' % len(rows) + ', '.join('%s %d' % (k, cnt[k]) for k in sorted(cnt)), '',
                  '| class | state | sources | why not |', '|---|---|---|---|']
        lines += [row(c, rows[c]) for c in sorted(rows)]
        lines += ['']
        print(title + ':', len(rows), cnt)
    os.makedirs(TOP + '/_output/qt4', exist_ok=True)
    open(TOP + '/_output/qt4/qview-classes.md', 'w').write('\n'.join(lines))
