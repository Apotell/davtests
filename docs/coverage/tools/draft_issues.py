"""draft_issues.py - draft davtests issues from the chapter reports, one file per chapter
(chapter-N.md, plus drafts.json with every draft). It files nothing: review the drafts, then open
the issues by hand.

  BUG-n        -> Bug   ("Verify: ..." Task when the report marks it UNVERIFIED), repro inlined
  TEST-n       -> Task  (a defect in a test)
  Not tested / UNVERIFIED requirements -> one Task per subclause
  OBS-n        -> not drafted (not an LRM violation)
  A finding with `fixed:` is not drafted.

Each chapter file starts with the chapter's skipped and failed cases in the regression run in
input/ (see covsite.py fetch).

  python draft_issues.py -o <folder outside the repository> [-c N ...]

Repros are read from chapter-N/repro/, with the messages of their baseline.txt (see repros.py and
repros.json for the HLC build they were recorded with).
"""
import argparse, collections, json, re, sys
from pathlib import Path
import yaml

REPO = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import covsite  # noqa: E402

URL = 'https://github.com/Apotell/davtests'
ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument('-o', '--output', required=True, help='folder for chapter-N.md and drafts.json')
ap.add_argument('-c', '--chapter', type=int, nargs='*', help='chapters (default: every chapter with a report)')
args = ap.parse_args()
OUT = Path(args.output)
OUT.mkdir(parents=True, exist_ok=True)
run = covsite.Run()
REPROS = covsite.jload(REPO / 'docs' / 'coverage' / 'repros.json', {})
RUN_NO = run.env.get('GITHUB_RUN_NUMBER', '?')
RUN_URL = '%s/actions/runs/%s' % (URL, run.env.get('GITHUB_RUN_ID', ''))


def as_list(v):
    return [] if v is None else (v if isinstance(v, list) else [v])


def scrub(s):
    s = re.sub(r'(?<![A-Za-z0-9])[A-Za-z]:[/\\][^\s"\'`]*[/\\]', '', s)   # local folders
    return s


def first_sentence(s, n=90):
    s = re.sub(r'\s+', ' ', str(s)).strip()
    s = re.split(r'(?<=[.;:])\s', s)[0].rstrip('.;:')
    return s if len(s) <= n else s[:n - 3].rsplit(' ', 1)[0] + '...'


class Chap:
    def __init__(self, n):
        self.n = n
        self.dir = REPO / ('docs/coverage/chapters/chapter-%d' % n)
        self.r = yaml.safe_load(open(self.dir / 'report.yaml', encoding='utf-8'))
        self.ch = covsite.Chapter(self.dir)
        self.local_repro = self.dir / 'repro'

    def link(self, p):
        rel = self.ch.paths.get(p)
        if rel is None and ('*' in p or '?' in p) and self.ch.expand(p):
            return '`%s` (%d programs)' % (p, len(self.ch.expand(p)))
        if rel is None:
            return '`%s`' % p
        return '[`%s`](%s/tree/master/hlc/Google/chapter-%d/%s)' % (p, URL, self.n, rel)

    def repro_dirs(self, f):
        """Repro folders a finding names: its repro_id, or every rNN its repro text cites."""
        names = []
        if self.local_repro.is_dir():
            names = sorted(p.name for p in self.local_repro.iterdir() if p.is_dir())
        want = as_list(f.get('repro_id'))
        for m in re.finditer(r'\b(r\d+[a-z]?)\b', str(f.get('repro', ''))):
            want.append(m.group(1))
        out = []
        for w in want:
            for d in names:
                if (d == w or d.startswith(w + '_')) and d not in out:
                    out.append(d)
        return out

    def repro_files(self, rid):
        """(name, text) of a repro's .sv and .hlc files, and its recorded messages."""
        files = []
        if (self.local_repro / rid).is_dir():
            for x in sorted((self.local_repro / rid).iterdir()):
                if x.suffix in ('.sv', '.svh', '.v', '.hlc', '.map') or x.name == 'baseline.txt':
                    files.append((x.name, x.read_text(encoding='utf-8', errors='replace')))
        return files


def bug_draft(c, f, by_finding):
    n = c.n
    body = ['**Clause:** IEEE 1800-2023 %s' % f.get('clause', ''), '',
            '**Expected (standard):** %s' % str(f.get('expected', '')).strip(), '',
            '**Actual (HLC):** %s' % str(f.get('actual', '')).strip(), '']
    rows = by_finding.get(f['id'])
    if rows:
        body += ['**Requirements affected:**'] + ['- %s %s' % (q['clause'], q['requirement']) for q in rows] + ['']
    rids = c.repro_dirs(f)
    if f.get('repro'):
        body += ['**Repro:** %s' % str(f['repro']).strip(), '']
    for rid in rids:
        files = c.repro_files(rid)
        if not files:
            continue
        hlc = [t for nm, t in files if nm.endswith('.hlc')]
        body.append('`%s` (`hlc %s`):' % (rid, hlc[0].strip() if hlc else '-f %s.hlc' % rid))
        for nm, t in sorted(files, key=lambda x: x[0] == 'baseline.txt'):
            if nm.endswith('.hlc'):
                continue
            if nm == 'baseline.txt':
                t = scrub(t).strip()
                if t and t != 'exit 0':
                    body += ['', 'HLC prints:', '```', t, '```']
                elif t == 'exit 0':
                    body += ['', 'HLC prints nothing (exit 0).']
            else:
                sep = '\\' if re.search(r'[A-Za-z]:\\', t) else '/'
                t2 = re.sub(r'(?<![A-Za-z0-9])[A-Za-z]:[\\/](?:[^"\s]*[\\/])?',
                            lambda m: ('C:\\path\\to\\' if sep == '\\' else '/path/to/'), t)
                body += ['', '`%s`' % nm, '```systemverilog', t2.rstrip(), '```']
                if t2 != t:
                    body.append('(The local folder of the original repro is replaced with a placeholder: put the folder that holds the included file there.)')
        body.append('')
    locked = as_list(f.get('locked_in_by'))
    if locked:
        body.append('**Tests that lock in the wrong behaviour:** ' + ', '.join(c.link(p) for p in locked))
    tests = []
    for q in rows or []:
        for p in as_list(q.get('asserted_by')) + [a.get('program') for a in as_list(q.get('against'))]:
            if p not in tests and p not in locked:
                tests.append(p)
    if tests:
        body.append('**Tests of the affected requirements:** ' + ', '.join(c.link(p) for p in tests))
    if f.get('component'):
        body.append('**Area:** %s' % f['component'])
    body.append('**Covered by a test:** %s' % str(f.get('covered_by', '')).strip())
    if f.get('evidence'):
        body += ['', '**Evidence:**', '', str(f['evidence']).strip()]
    title = str(f.get('title', f['id'])).strip()
    if f.get('unverified'):
        title = 'Verify: ' + title
    return {'type': 'Task' if f.get('unverified') else 'Bug', 'title': title, 'body': '\n'.join(body)}


def test_draft(c, f, by_finding):
    progs = as_list(f.get('program'))
    body = []
    if progs:
        body.append('**Test program%s:** %s' % ('s' if len(progs) > 1 else '', ', '.join(c.link(p) for p in progs)))
    if f.get('program_case'):
        body.append('**Program / case (as reported):** %s' % f['program_case'])
    if f.get('case'):
        body.append('**Case:** `%s`' % f['case'])
    body += ['', '**Defect:** %s' % str(f.get('defect', '')).strip(), '', '**Fix:** %s' % str(f.get('fix', '')).strip()]
    rows = by_finding.get(f['id'])
    if rows:
        body += ['', '**Requirements:**'] + ['- %s %s' % (q['clause'], q['requirement']) for q in rows]
    if progs:
        who = progs[0] if len(progs) == 1 else '%s and %d more' % (progs[0], len(progs) - 1)
        title = '%s: %s' % (who, first_sentence(f.get('defect', '')))
    else:
        title = 'Chapter %d tests: %s' % (c.n, first_sentence(f.get('defect', '')))
    return {'type': 'Task', 'title': title, 'body': '\n'.join(body)}


def chapter_drafts(c):
    r = c.r
    reqs = r['requirements']
    by_finding = collections.defaultdict(list)
    for q in reqs:
        for i in as_list(q.get('findings')):
            by_finding[i].append(q)
    drafts = []
    for f in r.get('findings', []) or []:
        fid = f.get('id', '')
        if f.get('fixed'):
            continue
        if fid.startswith('BUG-'):
            d = bug_draft(c, f, by_finding)
        elif fid.startswith('TEST-'):
            d = test_draft(c, f, by_finding)
        else:
            continue
        d['key'] = '%d/%s' % (c.n, fid)
        drafts.append(d)
    titles = {s['clause']: s['title'] for s in r.get('subclauses', []) or []}
    groups = collections.OrderedDict()
    for q in reqs:
        if q['status'] in ('Not tested', 'UNVERIFIED') and not q.get('outside_clause'):
            groups.setdefault((q['status'], q['clause']), []).append(q)
    for (st, cl), qs in groups.items():
        t = titles.get(cl, '')
        if st == 'Not tested':
            head = 'No test of the suite asserts these requirements of IEEE 1800-2023 %s "%s":' % (cl, t)
            title = 'Add tests for %s %s' % (cl, t)
        else:
            head = 'These requirements of IEEE 1800-2023 %s "%s" could not be confirmed from the definition model:' % (cl, t)
            title = 'Verify %s %s' % (cl, t)
        body = [head, ''] + ['- %s' % q['requirement'].strip() for q in qs]
        notes = [q.get('hlc_reports') for q in qs if q.get('hlc_reports') not in (None, '-', '')]
        if notes:
            body += ['', 'What HLC was seen to do (direct run, no test):'] + ['- %s' % scrub(x) for x in notes]
        drafts.append({'key': '%d/%s %s' % (c.n, st, cl), 'type': 'Task', 'title': title.strip(), 'body': '\n'.join(body)})
    for d in drafts:
        d['chapter'] = c.n
        d['labels'] = ['chapter-%d' % c.n]
    return drafts


def run_section(c):
    """Skipped and failed cases of the chapter in the current run."""
    L = []
    for test in run.chapter_tests(c.n):
        res = run.results.get(test)
        if not res:
            continue
        fail = sorted(res['FAIL'])
        skip = sorted(res['SKIPPED'] - res['PASS'])
        if fail or skip:
            path = 'hlc/' + test
            L.append('- [`%s`](%s/tree/master/%s): %s' % (test.split('/', 2)[-1], URL, path, '; '.join(
                ['FAILED `%s`' % x for x in fail] + ['skipped `%s`' % x for x in skip])))
    return L


def main():
    chapters = sorted(int(p.name.split('-')[1]) for p in (REPO / 'docs/coverage/chapters').glob('chapter-*') if (p / 'report.yaml').exists())
    if args.chapter:
        chapters = [n for n in chapters if n in args.chapter]
    every = []
    summary = []
    for n in chapters:
        c = Chap(n)
        drafts = chapter_drafts(c)
        every += drafts
        cnt = collections.Counter(d['type'] for d in drafts)
        rs = run_section(c)
        md = ['# Chapter %d: %s -- issue drafts' % (n, c.r['title']), '',
              'Drafts of davtests issues, label `chapter-%d`. Nothing is filed yet.' % n, '',
              '- Judgments: the chapter report of %s (HLC %s), updated for the tests of davtests %s.'
              % (c.r.get('reported') or c.r.get('run', '?'), c.r.get('reported_hlc') or '?', c.r.get('suite_commit', '?')),
              '- Repro messages: HLC %s, commit %s, built %s; recorded %s.'
              % (REPROS.get('hlc_version', '?'), REPROS.get('hlc_commit', '?'), REPROS.get('hlc_built', '?'), REPROS.get('recorded', '?')),
              '- Current results: regression run [%s](%s).' % (RUN_NO, RUN_URL),
              '- %d drafts: %d Bug, %d Task.' % (len(drafts), cnt['Bug'], cnt['Task']), '']
        md += ['## Skipped and failed cases in run %s' % RUN_NO, '']
        md += rs if rs else ['None.']
        md.append('')
        for d in drafts:
            md += ['---', '', '## [%s] %s' % (d['type'], d['title']), '', '*%s, labels: %s*' % (d['key'], ', '.join(d['labels'])), '', d['body'], '']
        (OUT / ('chapter-%d.md' % n)).write_text('\n'.join(md), encoding='utf-8')
        summary.append((n, len(drafts), cnt['Bug'], cnt['Task'], len(rs)))
    (OUT / 'drafts.json').write_text(json.dumps(every, indent=1), encoding='utf-8')
    for s in summary:
        print('chapter %d: %d drafts (%d Bug, %d Task), %d programs with skips/fails' % s)
    print('total', len(every))


main()
