"""Chapter programs that master's chapter reports count, and whether each is named in its report.yaml."""
import collections, fnmatch, json, re
from pathlib import Path
import yaml
REPO = Path(__file__).resolve().parents[4]
gt = json.load(open(REPO / 'out/coverage-report/v2/gtest/gtest.json'))
progs = collections.defaultdict(dict)
for k, r in gt.items():
    m = re.match(r'Google/chapter-(\d+)/(.+)', r['test'])
    if m:
        n = m[2] if '/' not in m[2] else k[5:]               # nested folders are named after their target (cov.py)
        progs[int(m[1])][m[2]] = {n, m[2], m[2].split('/')[-1], k[5:]}


def patterns(t):
    """Wildcards ("18.6.[1-3]--*") and ranges ("18.13.1--urandom_0 to 18.13.1--urandom_3") of program names."""
    out = set(re.findall(r'[\w.\-$\[\]]*[*?][\w.\-*?$\[\]]*', t))
    for a, i, b, j in re.findall(r'([\w.\-$]*?[a-z]\w*_)(\d+)\s+to\s+([\w.\-$]*?[a-z]\w*_)(\d+)', t):
        if a == b:
            out |= {a + str(k) for k in range(int(i), int(j) + 1)}
    return out


out = {}
for f in sorted((REPO / 'docs/coverage/chapters').glob('chapter-*/report.yaml'), key=lambda p: int(re.search(r'chapter-(\d+)', str(p))[1])):
    n = int(re.search(r'chapter-(\d+)', str(f))[1])
    text = f.read_text(encoding='utf-8')
    d = yaml.safe_load(text)
    globs = patterns(text)
    req = json.dumps([[q.get('asserted_by'), q.get('asserted_note'), q.get('against')] for q in d['requirements']])
    rglob = patterns(req)
    for p, names in progs.get(n, {}).items():
        def hit(t, gs):
            return any(re.search(r'(?<![\w.\-])%s(?![\w\-]|\.\w)' % re.escape(x), t) for x in names) or \
                any(len(g) > 3 and fnmatch.fnmatchcase(x, g) for x in names for g in gs)
        out['%d/%s' % (n, p)] = 'requirement' if hit(req, rglob) else 'elsewhere' if hit(text, globs) else 'not named'
c = collections.defaultdict(collections.Counter)
for k, v in out.items():
    c[int(k.split('/')[0])][v] += 1
for n in sorted(c):
    print(n, dict(c[n]))
print('total', sum(c.values(), collections.Counter()))
json.dump(out, open(REPO / 'out/coverage-report/v2/rest/named.json', 'w'), indent=0)
print([k for k, v in out.items() if v == 'not named'][:60])
