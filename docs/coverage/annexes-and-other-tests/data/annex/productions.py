"""Annex A productions with their subclause, from the annex text (annex/A.txt, written by the first report)."""
import collections, json, re
from pathlib import Path
HERE = Path(__file__).resolve().parent
NOISE = re.compile(r'Restrictions apply|IEEE Standard for SystemVerilog|IEEE STANDARD FOR|Copyright|^\s*\d+\s*$|Authorized licensed|IEEE Std 1800')
A = [l for l in (HERE.parents[1] / 'annex/A.txt').read_text(encoding='utf-8').splitlines() if not NOISE.search(l)]
heads = {h[0]: h[1] for h in json.load(open(HERE.parents[1] / 'annex/outline.json'))['A']['heads']}
DIGIT = {'strength0', 'strength1', 'delay2', 'delay3'}        # names that end in a digit; others end in footnote numbers
HEAD = re.compile(r'^\s*([a-z$][A-Za-z0-9_$]*?)(\d+(?:,\s*\d+)*)?\s*::\s*=\s*(.*)$')
sub, prods, cur, seen = None, {}, None, 0
for l in A:
    m = re.match(r'^\s{0,4}(A(?:\.\d+)+)\s+(\S.*)$', l)
    if m and m.group(1) in heads and m.group(2).strip() == heads[m.group(1)]:
        sub, cur = m.group(1), None
        continue
    if '::' in l and re.search(r'::\s*=', l):
        seen += len(re.findall(r'::\s*=', l))
        m = HEAD.match(l)
        if not m:
            print('NOT READ:', sub, '|', l.strip())
            continue
        cur = m.group(1)
        if cur + (m.group(2) or '') in DIGIT:
            cur += m.group(2)
        if cur in prods:
            print('TWICE:', cur, prods[cur]['sub'], sub)
        prods[cur] = {'sub': sub, 'foot': m.group(2), 'body': m.group(3)}
        continue
    if cur and l.strip():
        prods[cur]['body'] += ' ' + l.strip()
json.dump({'heads': heads, 'productions': prods}, open(HERE / 'productions.json', 'w'), indent=1)
c = collections.Counter(p['sub'] for p in prods.values())
print(seen, '"::=" in the text,', len(prods), 'productions in', len(c), 'subclauses')
