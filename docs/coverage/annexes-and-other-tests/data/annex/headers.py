"""Annexes K, L, M: compare the #define constants of the C headers in IEEE 1800-2023 with the headers HLC installs.

The annex text is read from the PDF in reading order (pdftotext -raw); the page layout mode splits some names
from their values. Writes annex/headers.json. Usage: python headers.py <PDF of IEEE 1800-2023>
"""
import json, re, shutil, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
PDF = Path(sys.argv[1])
PDFTOTEXT = shutil.which('pdftotext')
INC = REPO / 'build/include/hldb'
lay = (HERE.parents[1] / 'lrm/lrm.txt').read_text(encoding='utf-8', errors='replace').split('\f')
start = {}
for i, page in enumerate(lay):
    m = re.search(r'^\s*Annex ([A-Q])\s*$', page, re.M)
    if m and i > len(lay) // 2:
        start.setdefault(m.group(1), i + 1)            # 1-based PDF page
order = sorted(start, key=start.get)
DEF = re.compile(r'^\s*#\s*define\s+([A-Za-z_]\w*)\s+(\S+)', re.M)
NUM = re.compile(r'^-?(?:0[xX][0-9A-Fa-f]+|\d+)$')


def defs(text):
    return {k: v for k, v in DEF.findall(text)}


inst, where, blob = {}, {}, {}
for f in sorted(INC.glob('*vpi*.h')) + sorted(INC.glob('*dpi*.h')):
    t = f.read_text(encoding='utf-8', errors='replace')
    blob[f.name] = t
    for k, v in defs(t).items():
        inst.setdefault(k, v)
        where.setdefault(k, f.name)


def value(name, seen=()):
    """Number of an installed constant, following '#define a b'."""
    v = inst.get(name)
    if v is None or name in seen:
        return None
    return int(v, 0) if NUM.match(v) else value(v.strip('()'), seen + (name,))


NOISE = re.compile(r'^(?:\d+|IEEE Std 1800.*|IEEE S(?:TANDARD|tandard) (?:FOR|for) .*|PWNED.*|.*Copyright \u00a9.*|Authorized licensed use.*|.*Downloaded on.*|.*Restrictions apply.*)\s*$')


def tidy(text):
    text = '\n'.join(l for l in text.splitlines() if not NOISE.match(l))
    return re.sub(r'/\*.*?\*/|//[^\n]*', ' ', text, flags=re.S)


def funcs(text):
    """name -> prototype text without spaces, for the XXTERN / EETERN ... PROTO_PARAMS((...)) declarations."""
    out = {}
    for ret, name, args in re.findall(r'\b(?:XXTERN|EETERN)\s+([\w\s]+?\*?)\s*(\*?\w+)\s+PROTO_PARAMS\(\((.*?)\)\)\s*;', tidy(text), re.S):
        key = name.lstrip('*')
        out[key] = re.sub(r'\s+', '', ret + ('*' if name.startswith('*') else '') + '(' + args + ')')
    return out


def structs(text):
    """Tag and typedef names of the structures, with their member text without spaces."""
    t = tidy(text)
    return {m.group(1): re.sub(r'\s+', '', m.group(2)) for m in
            re.finditer(r'typedef\s+struct\s+(\w+)\s*\{(.*?)\}\s*s_\w+\s*,\s*\*\s*p_\w+\s*;', t, re.S)}


def aliases(text):
    return {k: v for k, v in re.findall(r'^\s*#\s*define\s+((?:vpi|cb|sv)\w+)\s+([A-Za-z(][^\n]*?)\s*(?:/\*.*)?$', text, re.M)}


res = {}
for a, hdr in (('I', 'svdpi.h'), ('K', 'vpi_user.h'), ('L', 'vpi_compatibility.h'), ('M', 'sv_vpi_user.h')):
    last = start[order[order.index(a) + 1]] - 1
    raw = subprocess.run([PDFTOTEXT, '-raw', '-enc', 'UTF-8', '-f', str(start[a]), '-l', str(last), str(PDF), '-'],
                         capture_output=True).stdout.decode('utf-8', 'replace')
    (HERE / ('raw_%s.txt' % a)).write_text(raw, encoding='utf-8')
    alld = defs(raw)
    d = {k: int(v, 0) for k, v in alld.items() if NUM.match(v)}
    other = {k: v for k, v in alld.items() if not NUM.match(v)}
    same = [k for k in d if value(k) == d[k]]
    diff = [[k, d[k], value(k), inst[k]] for k in d if k in inst and value(k) != d[k]]
    miss = [k for k in d if k not in inst]
    res[a] = {'header': hdr, 'pages': [start[a], last], 'installed': (INC / hdr).exists(), 'constants': len(d),
              'same': len(same), 'different': diff, 'missing': miss, 'not_numeric': other}
    ref = blob.get(hdr, '')
    fa, fi, sa, si, aa, ai = funcs(raw), funcs(ref), structs(raw), structs(ref), aliases(raw), aliases(ref)
    res[a].update(functions=len(fa), functions_missing=sorted(set(fa) - set(fi)), functions_other_prototype=
                  [[f, fa[f], fi[f]] for f in sorted(fa) if f in fi and fa[f] != fi[f]], structs=len(sa),
                  structs_missing=sorted(set(sa) - set(si)), structs_other=[[x, sa[x], si[x]] for x in sorted(sa) if x in si and sa[x] != si[x]],
                  aliases=aa, aliases_installed={k: ai.get(k, inst.get(k)) for k in aa})
    print(a, 'functions', len(fa), 'missing', res[a]['functions_missing'], 'other prototype', res[a]['functions_other_prototype'])
    print('   structs', len(sa), 'missing', res[a]['structs_missing'], 'other', res[a]['structs_other'])
    print('   aliases', [(k, v, res[a]['aliases_installed'][k]) for k, v in aa.items()])
    print(a, hdr, 'pages %d-%d' % (start[a], last), 'installed' if res[a]['installed'] else 'NOT installed', '| constants', len(d),
          'same', len(same), 'different', len(diff), 'missing', len(miss), '| other defines', len(other))
    print('   different:', diff[:60]); print('   missing:', miss); print('   other:', list(other.items())[:12])
json.dump(res, open(HERE / 'headers.json', 'w'), indent=1)
print(sorted(blob))
