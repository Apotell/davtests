"""Merge the shard results (compare.py) and settle the tests whose log text is not identical.

Windows spells three things in a log in its own way: "\\" in some paths, an extra empty line after each line that a
test captured from the console, and ".exe" in the program names of a usage text. kind becomes
  SAME      identical text
  WINDOWS   identical once those three spellings are taken as equal
  DIFF      anything else
Writes final.json (one entry per test) and prints the DIFF tests. Usage: python final.py
"""
import collections, glob, gzip, json, re, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import compare                                                      # noqa: E402
import log_compare                                                  # noqa: E402


def plain(t):
    t = t.replace('\\', '/').replace('hldb-reduce.exe', 'hldb-reduce').replace('/hlc.exe', '/hlc')
    return [l.rstrip() for l in t.split('\n') if l.strip()]


R = {}
for f in glob.glob(str(HERE / 'results/shard*.json')):
    for r in json.load(open(f, encoding='utf-8', errors='surrogateescape')):
        R[r['test']] = r
for f in glob.glob(str(HERE / 'results/again*.json')):
    for r in json.load(open(f, encoding='utf-8', errors='surrogateescape')):
        R[r['test']] = r
for t, r in R.items():
    if r['kind'] in ('SAME', 'NOLOG', 'NOGOLD'):
        continue
    new = gzip.open(HERE / 'newlogs' / (t.replace('/', '__') + '.log.gz'), 'rt', encoding='utf-8', errors='surrogateescape').read()
    old, ored = compare.sections(compare.load(compare.REPO / 'hlc' / t / (t.rsplit('/', 1)[-1] + '.log')))
    clean = log_compare.skip_noise(old, new)
    a, b = plain(old + '\n' + ored), plain(new if clean is None else clean)
    r['first_kind'], r['kind'] = r['kind'], 'WINDOWS' if a == b else 'DIFF'
    if r['kind'] == 'DIFF':
        sa, sb = collections.Counter(a), collections.Counter(b)
        r['lines_gone'], r['lines_new'] = list((sa - sb).elements())[:12], list((sb - sa).elements())[:12]
        print(t, '| exit', r.get('exit'), '| gone', sum((sa - sb).values()), [x[:150] for x in r['lines_gone'][:3]],
              '| new', sum((sb - sa).values()), [x[:150] for x in r['lines_new'][:3]])
json.dump(R, open(HERE / 'final.json', 'w', encoding='utf-8', errors='surrogateescape'), indent=0)
print(len(R), 'tests', dict(collections.Counter(r['kind'] for r in R.values())), 'script', dict(collections.Counter(r['status'] for r in R.values())),
      'exit', dict(collections.Counter(r.get('exit') for r in R.values())))
