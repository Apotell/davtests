"""Compare the logs of one shard of golden_run.py with the golden logs, text against text.

Usage: python compare.py <shard> <num_shards>
Reads  <checkout>/regression/<test>/<name>.log and hlc/<test>/<name>.log.
Writes results/shard<i>.json (one entry per test), diffs/<test>.diff and newlogs/<test>.log.gz for a test
whose log is not the same.

The golden log's coverage section is left out (golden_run.py does not write one). Run-to-run noise is
removed with the repository's own scripts/log_compare.py: the order of the messages and the -profile times.
"kind" of a test:
  SAME  the new log is the golden log, line by line
  TEXT  every fatal, syntax, error and warning message is the same; other text differs
  MSG   at least one of those messages was added, removed or changed
"""
import collections, difflib, gzip, json, os, re, sys
from multiprocessing import Pool
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
sys.path.insert(0, str(REPO / 'scripts'))
import log_compare, log_parser                                      # noqa: E402

SEP = re.compile(r'\n(?:#\*\*){40}\n\n')
SEVERE = ('FTL', 'SNT', 'ERR', 'WRN')
SPECS = log_parser.load_event_specs(REPO / 'build' / 'share' / 'hldb' / 'events.json')


def load(p):
    return p.read_bytes().decode('utf-8', errors='surrogateescape').replace('\r\n', '\n')


def sections(text):
    """(HLC log, reducer section) of a log; the coverage section is dropped."""
    parts = SEP.split(text)
    rest = [p for p in parts[1:] if 'mounts-filepath:' not in p[:2000]]
    return parts[0].rstrip('\n'), '\n'.join(rest).strip('\n')


def events(text):
    c, codes = collections.Counter(), collections.Counter()
    for e in log_parser.iter_log(text.split('\n'), SPECS):
        if isinstance(e, log_parser.LogEvent):
            sev = e.m_severity or 'INTERNAL'
            c[(sev, '%s%s' % (e.m_prefix or '', e.m_number if e.m_number is not None else ''), '\n'.join(e.m_lines))] += 1
            codes[sev] += 1
    return c, codes


def save_pp(test):
    """Keep the preprocessed source HLC wrote (-writepp) for the annex search: pp/<test>.gz holds each
    file as a "//== <path>" line and its text; over 12 MB only the words are kept."""
    lib = REPO / 'regression' / test / 'lib'
    files = [p for p in sorted(lib.rglob('*')) if p.is_file() and p.name != 'builtin.sv'] if lib.is_dir() else []
    if not files:
        return 0
    size = sum(p.stat().st_size for p in files)
    with gzip.open(HERE / 'pp' / (test.replace('/', '__') + '.gz'), 'wt', encoding='utf-8', errors='surrogateescape') as f:
        for p in files:
            t = load(p)
            if size > 12e6:
                t = ' '.join(sorted(set(re.findall(r'[$`]?[A-Za-z_][\w$]*', t))))
            f.write('//== %s\n%s\n' % (p.relative_to(lib).as_posix(), t))
    return size


def one(test):
    name = test.rsplit('/', 1)[-1]
    g, n = REPO / 'hlc' / test / (name + '.log'), REPO / 'regression' / test / (name + '.log')
    r = {'test': test, 'pp_bytes': save_pp(test)}
    rl = REPO / 'regression' / test / 'regression.log'
    if rl.is_file():
        m = re.search(r'Hlc terminated with exit code: (-?\w+)', load(rl))
        r['exit'] = m.group(1) if m else None
    if not n.is_file():
        r['kind'] = 'NOLOG'
        return r
    (new, nred) = sections(load(n))
    ev, codes = events(new)
    r['messages'] = dict(codes)
    r['syntax'] = sorted({k[2].split('\n')[0] for k in ev if k[0] == 'SNT'})[:5]
    if not g.is_file():
        r['kind'] = 'NOGOLD'
        return r
    (old, ored) = sections(load(g))
    clean = log_compare.skip_noise(old, new)
    clean = new if clean is None else clean.rstrip('\n')
    r['hlc_same'], r['reducer_same'] = clean == old, nred == ored
    if r['hlc_same'] and r['reducer_same']:
        r['kind'] = 'SAME'
        return r
    a, _ = events(old)
    add = [k for k in (ev - a).elements()]
    gone = [k for k in (a - ev).elements()]
    r['added'] = [list(k) for k in add if k[0] in SEVERE + ('INTERNAL',)]
    r['removed'] = [list(k) for k in gone if k[0] in SEVERE + ('INTERNAL',)]
    r['other_added'] = [list(k)[:2] for k in add if k[0] not in SEVERE + ('INTERNAL',)][:20]
    r['other_removed'] = [list(k)[:2] for k in gone if k[0] not in SEVERE + ('INTERNAL',)][:20]
    r['kind'] = 'MSG' if r['added'] or r['removed'] else 'TEXT'
    fn = test.replace('/', '__')
    d = list(difflib.unified_diff((old + '\n\n' + ored).split('\n'), (clean + '\n\n' + nred).split('\n'), 'golden', 'new', lineterm='', n=1)) \
        if len(old) + len(new) < 6e6 else ['(log over 3 MB: see newlogs)']
    r['diff_lines'] = sum(1 for l in d if l[:1] in '+-' and l[:3] not in ('+++', '---'))
    (HERE / 'diffs' / (fn + '.diff')).write_text('\n'.join(d) + '\n', encoding='utf-8', errors='surrogateescape')
    with gzip.open(HERE / 'newlogs' / (fn + '.log.gz'), 'wt', encoding='utf-8', errors='surrogateescape') as f:
        f.write(new + '\n\n' + nred + '\n')
    return r


def main():
    shard, num = int(sys.argv[1]), int(sys.argv[2])
    for d in ('results', 'diffs', 'newlogs', 'pp'):
        (HERE / d).mkdir(exist_ok=True)
    status = {}
    for l in (REPO / 'regression' / 'regression.csv').read_text(encoding='utf-8-sig').splitlines():
        c = [x.strip() for x in l.strip().strip('|').split('|')]
        if len(c) > 5 and '/' in c[0]:
            status[c[0]] = c[1:]
    with Pool(3) as p:
        res = p.map(one, sorted(status), chunksize=8)
    for r in res:
        r['status'] = status[r['test']][0]
        r['cpu'] = float(status[r['test']][8])
    json.dump(res, open(HERE / 'results' / ('shard%d.json' % shard), 'w', encoding='utf-8', errors='surrogateescape'), indent=0)
    print('shard %d/%d: %d tests' % (shard, num, len(res)), dict(collections.Counter(r['kind'] for r in res)),
          'script:', dict(collections.Counter(r['status'] for r in res)), 'exit:', dict(collections.Counter(r.get('exit') for r in res)))


if __name__ == '__main__':
    main()
