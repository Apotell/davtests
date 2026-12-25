#!/usr/bin/env python3
"""new_tests.py - which tests were added or changed since a chapter report was written, and which
requirements they may assert.

A report is judged against the test suite of one commit (suite_commit in report.yaml). When tests are
added later, the judgments go stale: a requirement written up as "Not tested" may be asserted now, a
skipped case may pass. This script lists, per chapter, the test programs and gtest cases that were
added, changed or removed between that commit and a newer one (origin/master by default), with each
case's result in the regression run in input/ (PASS, SKIPPED, FAIL, or "not run" when the run is of
another commit), and puts them next to the requirements of the same clause.

It also compares each case's result in that run with the result the report was judged against
(chapter-N/judged_cases.json): a case that was skipped and passes now may mean a bug is fixed, a case
that passed and is skipped now may mean a new gap.

It changes nothing in the reports: read its output, open the tests it points at, and edit report.yaml
by hand (asserted_by, status, hlc_reports, findings; a bug that is gone gets `fixed:`). Then set
suite_commit in report.yaml to the newer commit, and record the run's results as the new baseline:

  python new_tests.py [-c N ...] [--to origin/master] [--since COMMIT] [-o new_tests.md] [--json new_tests.json]
  python new_tests.py --snapshot [-c N ...]     # write judged_cases.json from the run in input/
"""
import argparse, collections, fnmatch, json, re, subprocess, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import covsite  # noqa: E402

GIT = covsite.os.environ.get('GIT', 'git')
TEST_RX = re.compile(r'^\s*TEST(?:_F|_P)?\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)', re.M)
CLAUSE_RX = re.compile(r'^(\d+(?:\.\d+)*)')
SKIPS = {}


def git(*args):
    r = subprocess.run([GIT, '-C', str(covsite.REPO)] + list(args), capture_output=True, text=True,
                       encoding='utf-8', errors='replace')
    return r.stdout if r.returncode == 0 else None


def cases(commit, path):
    src = git('show', '%s:%s' % (commit, path)) if commit else None
    return ['%s.%s' % m for m in TEST_RX.findall(src or '')]


def clause_of(ch, prog, cmap):
    """The 2023 clause a program counts under: clause_map.json first, then the number its folder
    name (or the nearest parent folder) starts with."""
    leaf = prog.rsplit('/', 1)[-1]
    for pat, c in cmap.items():
        if fnmatch.fnmatchcase(leaf, pat) or fnmatch.fnmatchcase(prog, pat):
            return c
    for part in reversed(prog.split('/')):
        m = CLAUSE_RX.match(part)
        if m:
            return m.group(1).rstrip('.')
    return str(ch.n)


def skip_reasons():
    """gtest case -> the message of its GTEST_SKIP, from the run's logs."""
    out = {}
    for log in sorted((covsite.INPUT / 'cpp_tests').glob('*/LastTest.log')):
        msg = []
        for line in log.read_text(encoding='utf-8', errors='replace').splitlines():
            if re.search(r'\.cpp:\d+: Skipped$', line):
                msg = []
                continue
            m = re.match(r'^\[  SKIPPED \] (\S+?\.\S+?) \(\d+ ms\)', line)
            if m:
                out[m.group(1)] = ' '.join(x.strip() for x in msg if x.strip())
                msg = []
            elif line.startswith('['):
                msg = []
            else:
                msg.append(line)
    return out


def judged_cases(ch):
    """The case results the report was judged against: {program/Suite.Case: status}, or None."""
    d = covsite.jload(ch.dir / 'judged_cases.json', None)
    return d.get('cases', {}) if d else None


def run_cases(ch, run):
    """The case results of the run in input/, keyed like judged_cases.json (folder path of the program)."""
    out = {}
    pre = 'Google/chapter-%d/' % ch.n
    for test, r in run.results.items():
        if test.startswith(pre):
            for st in ('PASS', 'SKIPPED', 'FAIL'):
                for c in r[st]:
                    out.setdefault('%s/%s' % (test[len(pre):], c), st)
    return out


def status_changes(ch, run):
    """[(case, old status, new status)] for cases whose result changed; a program the old results name
    by its folder name is found under its current path."""
    old = judged_cases(ch)
    if old is None:
        return None
    new = run_cases(ch, run)
    by_case = collections.defaultdict(list)
    for k in new:
        by_case[k.rsplit('/', 1)[1]].append(k)
    out = []
    for k, st in old.items():
        prog, case = k.rsplit('/', 1)
        rel = ch.paths.get(prog, prog)
        now = new.get('%s/%s' % (rel, case))
        if now is None and len(by_case.get(case, [])) == 1:
            now = new[by_case[case][0]]
        if now != st:
            out.append((k, st, now or 'gone'))
    return sorted(out)


def related(req_clause, prog_clause):
    """A program of clause 28.12.1 may assert requirements of 28.12.1 and of 28.12 (its parent)."""
    return prog_clause == req_clause or prog_clause.startswith(req_clause + '.')


def survey(ch, to, since, run):
    base = since or ch.report.get('suite_commit')
    if not base:
        return None
    root = 'hlc/Google/chapter-%d' % ch.n
    cmap = covsite.jload(ch.dir / 'clause_map.json', {})
    progs = collections.OrderedDict()
    out = git('diff', '--name-status', '--find-renames', base, to, '--', root)
    for line in (out or '').splitlines():
        p = line.split('\t')
        st, path = p[0][0], p[-1]
        if not re.search(r'/test_[^/]+\.cpp$', path):
            continue
        old_path = p[1] if st == 'R' else path
        prog = path[len(root) + 1:].rsplit('/', 1)[0]
        now = cases(to, path) if st != 'D' else []
        before = cases(base, old_path) if st != 'A' else []
        res = run.results.get('Google/chapter-%d/%s' % (ch.n, prog)) or {}
        status = {}
        for c in now:
            for k in ('FAIL', 'SKIPPED', 'PASS'):
                if c in res.get(k, ()):
                    status[c] = k
                    break
            else:
                status[c] = 'not run'
        progs[prog] = {
            'change': {'A': 'added', 'D': 'removed', 'R': 'renamed', 'M': 'changed'}.get(st, 'changed'),
            'clause': clause_of(ch, prog, cmap),
            'added_cases': [c for c in now if c not in before],
            'removed_cases': [c for c in before if c not in now],
            'status': status,
            'skips': {c: SKIPS.get(c, '') for c, v in status.items() if v == 'SKIPPED'},
            'events': sorted(run.asserted_events('Google/chapter-%d/%s' % (ch.n, prog)) or []),
        }
    reqs = []
    for i, q in enumerate(ch.report.get('requirements', []) or [], 1):
        cand = [p for p, v in progs.items() if v['change'] != 'removed' and v['added_cases'] and related(q['clause'], v['clause'])]
        if cand:
            reqs.append({'index': i, 'clause': q['clause'], 'status': q.get('status'),
                         'requirement': q.get('requirement', ''), 'asserted_by': covsite.as_list(q.get('asserted_by')),
                         'candidates': cand})
    claimed = {p for r in reqs for p in r['candidates']}
    return {'chapter': ch.n, 'since': base, 'to': to, 'programs': progs, 'requirements': reqs,
            'status_changes': status_changes(ch, run),
            'unclaimed': [p for p, v in progs.items() if v['added_cases'] and p not in claimed]}


def markdown(s):
    L = ['## Chapter %d (%s..%s)' % (s['chapter'], s['since'], s['to']), '']
    P = s['programs']
    n_add = sum(1 for v in P.values() if v['change'] == 'added')
    n_cases = sum(len(v['added_cases']) for v in P.values())
    L.append('%d programs added, %d changed, %d removed; %d new cases.' % (
        n_add, sum(1 for v in P.values() if v['change'] in ('changed', 'renamed')),
        sum(1 for v in P.values() if v['change'] == 'removed'), n_cases))
    L.append('')

    def prog_block(p):
        v = P[p]
        cnt = collections.Counter(v['status'].get(c, '') for c in v['added_cases'])
        ev = (' -- expects %s' % ', '.join(v['events'])) if v['events'] else ''
        out = ['- `%s` (%s, clause %s): %s%s' % (p, v['change'], v['clause'],
                                               ', '.join('%d %s' % (k, s_) for s_, k in sorted(cnt.items())), ev),
               '  - ' + ', '.join(c.split('.', 1)[1] for c in v['added_cases'])]
        for c in v['added_cases']:
            if v['skips'].get(c) is not None:
                out.append('  - SKIPPED %s: %s' % (c.split('.', 1)[1], v['skips'][c][:300]))
        return out
    if s['requirements']:
        L += ['Requirements with new cases in their clause:', '']
    for r in s['requirements']:
        L.append('- req %d `%s` **%s**: %s' % (r['index'], r['clause'], r['status'], ' '.join(r['requirement'].split())))
        if r['asserted_by']:
            L.append('  - asserted by: %s' % ', '.join(r['asserted_by']))
        L.append('  - new: %s' % ', '.join(r['candidates']))
    news = [p for p, v in P.items() if v['added_cases']]
    if news:
        L += ['', 'Programs with new cases:', '']
        for p in news:
            L.extend(prog_block(p))
    if s['unclaimed']:
        L += ['', 'Of these, under no requirement of their clause: %s' % ', '.join(s['unclaimed'])]
    sc = s.get('status_changes')
    if sc is None:
        L += ['', 'No judged_cases.json: case results not compared.']
    elif sc:
        moved = [x for x in sc if x[2] != 'gone']
        L += ['', 'Case results that changed since the report (%d; %d cases gone):' % (len(moved), len(sc) - len(moved)), '']
        for k, a_, b_ in moved:
            why = SKIPS.get(k.rsplit('/', 1)[1], '') if b_ == 'SKIPPED' else ''
            L.append('- `%s`: %s -> %s%s' % (k, a_, b_, (': ' + why[:200]) if why else ''))
    rem = [p for p, v in P.items() if v['removed_cases']]
    if rem:
        L += ['', 'Cases removed:', '']
        for p in rem:
            L.append('- `%s`: %s' % (p, ', '.join(P[p]['removed_cases'])))
    L.append('')
    return '\n'.join(L)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('-c', '--chapter', type=int, nargs='*')
    ap.add_argument('--to', default='origin/master', help='the newer suite commit (default origin/master)')
    ap.add_argument('--since', help='the older commit (default: suite_commit of each report)')
    ap.add_argument('-o', '--output', help='write the markdown here instead of printing it')
    ap.add_argument('--json', help='also write the survey as JSON')
    ap.add_argument('--snapshot', action='store_true', help='write each chapter''s judged_cases.json from the run in input/')
    a = ap.parse_args()
    global SKIPS
    run = covsite.Run()
    SKIPS = skip_reasons()
    to_sha = (git('rev-parse', a.to) or '').strip()
    run_sha = (run.meta.get('davtests') or {}).get('sha') or run.sha
    if run.ok and to_sha and run_sha != to_sha:
        print('note: the run in input/ is of davtests %s, not %s (%s): cases added since show as "not run"'
              % (run_sha[:10], a.to, to_sha[:10]), file=sys.stderr)
    if a.snapshot:
        meta = run.meta or {}
        for ch in covsite.load_chapters(a.chapter):
            cases = run_cases(ch, run)
            data = {'suite_commit': (meta.get('davtests') or {}).get('sha', run.sha)[:10],
                    'run': 'hlc regression run %s (HLC %s, %s)' % (run.env.get('GITHUB_RUN_NUMBER', '?'),
                                                                    (meta.get('hlc') or {}).get('version', '?'),
                                                                    (meta.get('hlc') or {}).get('sha', '?')[:11]),
                    'cases': dict(sorted(cases.items()))}
            (ch.dir / 'judged_cases.json').write_text(json.dumps(data, indent=1) + '\n', encoding='utf-8', newline='\n')
            print('chapter %d: %d cases' % (ch.n, len(cases)))
        return
    surveys = []
    for ch in covsite.load_chapters(a.chapter):
        if ch.report is None:
            continue
        s = survey(ch, a.to, a.since, run)
        if s is None:
            print('chapter %d: report.yaml has no suite_commit (use --since)' % ch.n, file=sys.stderr)
            continue
        surveys.append(s)
    md = '\n'.join(markdown(s) for s in surveys if s['programs'] or s['status_changes'])
    if not md:
        md = 'No test changes and no changed results since the suite_commit of the chapters surveyed.\n'
    if a.output:
        Path(a.output).write_text(md, encoding='utf-8')
    else:
        sys.stdout.write(md)
    if a.json:
        Path(a.json).write_text(json.dumps(surveys, indent=1), encoding='utf-8')


if __name__ == '__main__':
    main()
