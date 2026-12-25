#!/usr/bin/env python3
"""cov.py - the mechanical steps of the LRM coverage and defect report.

Python 3.8+, standard library only. Every command takes the evidence root (-e) and,
where it applies, the chapter number (-c). Paths of the tools are stored once by `init`
in <evidence root>/settings.json.

  init      store the paths of the suite checkout, build tree, HLC install, LRM PDF, tools
  programs  list the chapter's test programs, fixtures, fixture metadata and file hashes
  build     build the chapter's test targets with ninja (starts a new run snapshot)
  run       run every built test program directly (no ctest), one at a time
  collect   parse gtest XML and run logs into cases.json, diag.json, results.md, skeleton.md
  full      programs + build + run + collect
  diff      compare two run snapshots (statuses, cases, HLC messages, changed test files)
  lrm       extract the clause text and its requirement sentences from the LRM PDF
  inventory one text file per program: fixture source, .hlc, test header, assertions per case
  dump      run HLC directly on one program's command file (model dump in hlc.log)
  repro     new <id> | run [ids] [--baseline]: minimal fixtures and their HLC messages
  export    copy a run snapshot (results, HLC messages, repros) into the repository's
            docs/coverage/chapters/chapter-N/, with local paths removed
  doc2txt   (migration only) turn saved Claude Docs reads of an old report into compact text
  lint      (migration only) checks on saved Claude Docs reads of an old report; the
            repository's reports are checked by docs/coverage/tools/covsite.py validate

A program named after another edition's subclause number is counted under its IEEE 1800-2023
subclause when docs/coverage/chapters/chapter-N/clause_map.json in the davtests checkout maps
it: {"<program name or glob>": "<subclause>"}, for example {"7.4.3_arrays_*": "7.4.6"}. Keys
starting with "_" are comments. The map is committed with the report; it changes only when the
suite adopts another edition's numbering.
"""
import argparse, collections, datetime, fnmatch, glob, hashlib, json, os, platform, re, shutil, subprocess, sys
import xml.etree.ElementTree as ET

DIAG = re.compile(r'\[(FTL|FAT|ERR|SNT|WRN|NTE):([A-Z]+\d+)\]\s*(.*)')
SKIP_NOTES = {'EL6904', 'EL6905'}
DIAG_CONT = re.compile(r'^\s+\$(Source|Scratch)\d*/')


def jload(p, default=None):
    if not os.path.exists(p):
        return default
    with open(p, encoding='utf-8') as f:
        return json.load(f)


def jsave(p, obj):
    os.makedirs(os.path.dirname(p) or '.', exist_ok=True)
    with open(p, 'w', encoding='utf-8') as f:
        json.dump(obj, f, indent=1, ensure_ascii=False)


def wtext(p, s):
    os.makedirs(os.path.dirname(p) or '.', exist_ok=True)
    with open(p, 'w', encoding='utf-8') as f:
        f.write(s)


def rtext(p):
    with open(p, encoding='utf-8', errors='replace') as f:
        return f.read()


def sha1(p):
    if not p or not os.path.exists(p):
        return ''
    with open(p, 'rb') as f:
        return hashlib.sha1(f.read()).hexdigest()[:12]


def settings(a):
    s = jload(os.path.join(a.evidence, 'settings.json'))
    if not s:
        sys.exit('No settings.json in %s: run `cov.py init` first.' % a.evidence)
    return s


def cdir(a):
    return os.path.join(a.evidence, 'chapter-%s' % a.chapter)


def hlc_exe(s):
    for n in ('hlc.exe', 'hlc'):
        p = os.path.join(s['hlc'], 'bin', n)
        if os.path.exists(p):
            return p
    sys.exit('hlc not found under %s/bin' % s['hlc'])


def env_with_hlc(s):
    e = dict(os.environ)
    extra = [os.path.join(s['hlc'], 'bin'), os.path.join(s['hlc'], 'lib'), os.path.join(s['build'], 'bin')]
    e['PATH'] = os.pathsep.join(extra + [e.get('PATH', '')])
    return e


def ckey(c):
    n = [int(x) for x in re.findall(r'\d+', c or '')]
    return n or [9999]


def clause_map_path(a):
    """The chapter's clause map lives in the repository, next to report.yaml: it is persistent
    data that changes only when the suite adopts another edition's numbering."""
    return os.path.join(settings(a)['suite'], 'docs', 'coverage', 'chapters', 'chapter-%s' % a.chapter,
                        'clause_map.json')


def apply_clause_map(a, progs):
    """Count each program under the subclause the chapter's clause_map.json gives it (exact name
    first, then glob keys); keep the number its name or fixture tag carries as clause_named."""
    cmap = {k: v for k, v in jload(clause_map_path(a), {}).items() if not k.startswith('_')}
    moved = 0
    for p in progs:
        p.setdefault('clause_named', p['clause'])
        c = cmap.get(p['name']) or next((v for k, v in cmap.items() if fnmatch.fnmatchcase(p['name'], k)), None)
        p['clause'] = c or p['clause_named']
        moved += p['clause'] != p['clause_named']
    progs.sort(key=lambda p: (ckey(p['clause']), p['name']))
    return moved


def clean_diag(line):
    line = re.sub(r'\$(Source|Scratch)\d*/[^:\s]*?\.s?vh?:', '', line)
    return line.strip()


def diag_lines(text):
    """One line per HLC message. A message HLC continues on indented lines that start with a
    source path (a second position, such as "closing label" or "previous key") keeps them,
    joined with a space."""
    out, seen = [], set()
    lines = text.splitlines()
    i = 0
    while i < len(lines):
        m = DIAG.search(lines[i])
        i += 1
        if not m or m.group(2) in SKIP_NOTES:
            continue
        msg = m.group(0)
        while i < len(lines) and DIAG_CONT.match(lines[i]):
            msg += ' ' + lines[i].strip()
            i += 1
        l = clean_diag(msg)
        if l not in seen:
            seen.add(l)
            out.append(l)
    return out


# ---------------------------------------------------------------- init / programs

def cmd_init(a):
    s = dict(suite=os.path.abspath(a.suite), build=os.path.abspath(a.build), hlc=os.path.abspath(a.hlc),
             lrm_pdf=os.path.abspath(a.lrm_pdf), ninja=a.ninja, pdftotext=a.pdftotext)
    problems = []
    if not os.path.isdir(os.path.join(s['suite'], 'hlc', 'Google')):
        problems.append('suite: no hlc/Google folder in %s' % s['suite'])
    if not os.path.exists(os.path.join(s['build'], 'build.ninja')):
        problems.append('build: no build.ninja in %s (configure the CMake tree first)' % s['build'])
    if not glob.glob(os.path.join(s['hlc'], 'bin', 'hlc*')):
        problems.append('hlc: no bin/hlc in %s' % s['hlc'])
    if not os.path.exists(s['lrm_pdf']):
        problems.append('lrm_pdf: file not found: %s' % s['lrm_pdf'])
    for tool in ('ninja', 'pdftotext'):
        if not (shutil.which(s[tool]) or os.path.exists(s[tool])):
            problems.append('%s: not found: %s' % (tool, s[tool]))
    jsave(os.path.join(a.evidence, 'settings.json'), s)
    print(json.dumps(s, indent=1))
    print('\n'.join(problems) if problems else 'All paths found.')


def parse_meta(sv_text):
    m = re.search(r'/\*(.*?)\*/', sv_text, re.S)
    meta = {}
    if m:
        for l in m.group(1).splitlines():
            mm = re.match(r'\s*:(\w+):\s*(.*)', l)
            if mm:
                meta[mm.group(1)] = mm.group(2).strip()
    return meta


def cmd_programs(a):
    s = settings(a)
    base = os.path.join(s['suite'], 'hlc', 'Google', 'chapter-%s' % a.chapter)
    progs = []
    # Programs sit one folder below the chapter, or deeper (chapter 7: arrays/associative/alloc).
    for cpp in sorted(glob.glob(os.path.join(base, '**', 'test_*.cpp'), recursive=True)):
        d = os.path.dirname(cpp)
        target = os.path.basename(cpp)[:-4]
        # A nested folder name (basic, packed...) repeats across the chapter: name it after
        # its unique target instead, which also carries the clause (test_7.8.7_array_...).
        nested = os.path.dirname(os.path.relpath(d, base)) != ''
        name = target[5:] if nested and target.startswith('test_') else os.path.basename(d)
        hlcs = glob.glob(os.path.join(d, '*.hlc'))
        hlc = hlcs[0] if hlcs else ''
        hlc_text = rtext(hlc).strip() if hlc else ''
        toks = hlc_text.split()
        sv_at = next((i for i in range(len(toks) - 1, -1, -1) if toks[i].endswith('.sv')), -1)
        sv_name = toks[sv_at] if sv_at >= 0 else ''
        # The fixture is relative to the last -wd before it (UVM programs pass the UVM folder first).
        wds = [i for i, t in enumerate(toks[:max(sv_at, 0)]) if t == '-wd' and i + 1 < len(toks)]
        wd = toks[wds[-1] + 1] if wds else '.'
        sv = os.path.normpath(os.path.join(d, wd, sv_name)) if sv_name else ''
        meta = parse_meta(rtext(sv)) if sv and os.path.exists(sv) else {}
        tags = meta.get('tags', '')
        clause = next((t for t in tags.split() if re.match(r'^\d+(\.\d+)*$', t)), '')
        if not clause:
            mm = (re.match(r'^(\d+(?:\.\d+)*)', name)
                  or re.match(r'^(\d+(?:\.\d+)*)', os.path.basename(sv)))
            clause = mm.group(1) if mm else '?'
        progs.append(dict(name=name, target=target, dir=d, cpp=cpp, hlc=hlc, hlc_args=hlc_text,
                          sv=sv, sv_exists=bool(sv and os.path.exists(sv)), clause=clause, meta=meta,
                          should_fail=meta.get('should_fail_because', ''), defines=meta.get('defines', ''),
                          numbered=bool(re.match(r'^\d', name)),
                          hash=dict(cpp=sha1(cpp), hlc=sha1(hlc), sv=sha1(sv))))
    moved = apply_clause_map(a, progs)
    jsave(os.path.join(cdir(a), 'programs.json'), progs)
    print('%d programs in %s' % (len(progs), base))
    if moved:
        print('  %d programs counted under another subclause by clause_map.json' % moved)
    for p in progs:
        if not p['sv_exists'] or not p['hlc']:
            print('  missing fixture or .hlc:', p['name'])
        if p['defines'] and '+define+' not in p['hlc_args']:
            print('  :defines: %s not passed by %s.hlc' % (p['defines'], p['name']))
    return progs


def load_programs(a, only=None):
    progs = jload(os.path.join(cdir(a), 'programs.json'))
    if progs is None:
        progs = cmd_programs(a)
    if only:
        want = set(only)
        progs = [p for p in progs if p['name'] in want or p['target'] in want]
    return progs


# ---------------------------------------------------------------- build / run / collect

def run_dir(a, create=False):
    runs = os.path.join(cdir(a), 'runs')
    if create:
        name = getattr(a, 'name', None) or datetime.datetime.now().strftime('%Y%m%d-%H%M%S')
        d = os.path.join(runs, name)
        os.makedirs(os.path.join(d, 'run'), exist_ok=True)
        wtext(os.path.join(runs, 'latest'), name)
        return d
    name = getattr(a, 'run', None) or (rtext(os.path.join(runs, 'latest')).strip()
                                       if os.path.exists(os.path.join(runs, 'latest')) else '')
    if not name:
        sys.exit('No run snapshot yet: run `cov.py build` first.')
    return os.path.join(runs, name)


def tool_version(cmd, env=None):
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=60, env=env)
        return (r.stdout + r.stderr).strip().splitlines()[:2]
    except Exception as ex:
        return ['unavailable: %s' % ex]


def cmd_build(a):
    s = settings(a)
    progs = load_programs(a, a.only)
    rd = run_dir(a, create=True)
    git = tool_version(['git', '-C', s['suite'], 'log', '-1', '--format=%h %ci %s'])
    info = dict(date=datetime.datetime.now().isoformat(timespec='seconds'), os=platform.platform(),
                suite=s['suite'], suite_commit=git, hlc_version=tool_version([hlc_exe(s), '--version'], env_with_hlc(s)),
                programs=len(progs))
    jsave(os.path.join(rd, 'run_info.json'), info)
    shutil.copy(os.path.join(cdir(a), 'programs.json'), os.path.join(rd, 'programs.json'))
    targets = [p['target'] for p in progs]
    cmd = [s['ninja'], '-C', s['build'], '-k', '0'] + targets
    if not targets:  # ninja with no target builds the whole tree: never do that
        cmd = ['(no targets: ninja not run)']
        r = subprocess.CompletedProcess(cmd, 0, '', '')
    else:
        r = subprocess.run(cmd, capture_output=True, text=True, errors='replace')
    wtext(os.path.join(rd, 'build.log'), ' '.join(cmd) + '\n' + r.stdout + r.stderr)
    failed = [l for l in (r.stdout + r.stderr).splitlines() if l.startswith('FAILED:')]
    status = {}
    for t in targets:
        bad = any(re.search(r'[\\/ ]' + re.escape(t) + r'(\.dir|\.exe|\b)', l) for l in failed)
        exe = os.path.join(s['build'], 'bin', t + ('.exe' if os.name == 'nt' else ''))
        status[t] = 'BUILD ERROR' if bad or not os.path.exists(exe) else 'OK'
    jsave(os.path.join(rd, 'build.json'), status)
    nbad = sum(v != 'OK' for v in status.values())
    print('run snapshot %s: %d targets built, %d BUILD ERROR (ninja exit %d)' % (os.path.basename(rd), len(targets) - nbad, nbad, r.returncode))
    for t, v in status.items():
        if v != 'OK':
            print('  BUILD ERROR', t)


def cmd_run(a):
    s = settings(a)
    progs = load_programs(a, a.only)
    rd = run_dir(a)
    build = jload(os.path.join(rd, 'build.json'), {})
    env = env_with_hlc(s)
    os.makedirs(os.path.join(rd, 'run'), exist_ok=True)
    odd = []
    for p in progs:
        t = p['target']
        if build.get(t, 'OK') != 'OK':
            continue
        exe = os.path.join(s['build'], 'bin', t + ('.exe' if os.name == 'nt' else ''))
        xmlp = os.path.join(rd, 'run', t + '.xml')
        try:
            r = subprocess.run([exe, '--gtest_output=xml:' + xmlp], cwd=p['dir'], env=env, capture_output=True,
                               text=True, errors='replace', timeout=a.timeout)
            code, out = r.returncode, r.stdout + r.stderr
        except subprocess.TimeoutExpired as ex:
            code, out = 'TIMEOUT', str(ex)
        wtext(os.path.join(rd, 'run', t + '.log'), out)
        wtext(os.path.join(rd, 'run', t + '.exit'), str(code))
        if code not in (0, 1):
            odd.append('%s exit %s' % (t, code))
    print('ran %d programs into %s' % (len(progs), os.path.join(rd, 'run')))
    for o in odd:
        print('  ', o)


def parse_xml(p):
    cases = []
    root = ET.parse(p).getroot()
    for suite in root.iter('testsuite'):
        for tc in suite.findall('testcase'):
            st, msg = 'PASS', ''
            if tc.find('failure') is not None:
                st = 'FAIL'
                msg = '\n'.join((f.get('message') or f.text or '') for f in tc.findall('failure'))
            elif tc.find('skipped') is not None or tc.get('result') == 'skipped':
                st = 'SKIPPED'
                sk = tc.find('skipped')
                msg = (sk.get('message') or sk.text or '') if sk is not None else ''
            elif tc.get('status') == 'notrun':
                st = 'DISABLED'
            cases.append(dict(suite=suite.get('name'), test=tc.get('name'), status=st, msg=msg.strip()))
    return cases


def cmd_collect(a):
    rd = run_dir(a, create=bool(a.from_dir))
    src = a.from_dir or os.path.join(rd, 'run')
    if a.from_dir:
        shutil.copy(os.path.join(cdir(a), 'programs.json'), os.path.join(rd, 'programs.json'))
        jsave(os.path.join(rd, 'run_info.json'), dict(imported_from=os.path.abspath(a.from_dir)))
    progs = jload(os.path.join(rd, 'programs.json')) or load_programs(a)
    apply_clause_map(a, progs)  # the current map also applies to an older snapshot
    build = jload(os.path.join(rd, 'build.json'), {})
    cases, per, diag = [], {}, {}
    for p in progs:
        t = p['target']
        xmlp, logp, exitp = (os.path.join(src, t + x) for x in ('.xml', '.log', '.exit'))
        code = rtext(exitp).strip() if os.path.exists(exitp) else ''
        log = rtext(logp) if os.path.exists(logp) else ''
        diag[p['name']] = diag_lines(log)
        row = dict(name=p['name'], target=t, clause=p['clause'], exit=code, PASS=0, FAIL=0, SKIPPED=0, DISABLED=0, total=0, state='')
        if build.get(t, 'OK') != 'OK':
            row['state'] = 'BUILD ERROR'
        elif not os.path.exists(xmlp):
            row['state'] = 'CRASH' if code not in ('', '0', '1') else 'NOT RUN'
        else:
            try:
                cs = parse_xml(xmlp)
            except ET.ParseError:
                cs, row['state'] = [], 'CRASH'
            for c in cs:
                c['program'] = p['name']
                row[c['status']] += 1
                row['total'] += 1
            cases += cs
            if code not in ('0', '1', ''):
                row['state'] = 'CRASH'
        per[p['name']] = row
    jsave(os.path.join(rd, 'cases.json'), cases)
    jsave(os.path.join(rd, 'programs_result.json'), per)
    jsave(os.path.join(rd, 'diag.json'), diag)
    # section 3 table
    by = {}
    for r in per.values():
        b = by.setdefault(r['clause'], dict(programs=0, total=0, PASS=0, FAIL=0, SKIPPED=0, be=0, crash=0))
        b['programs'] += 1
        for k in ('total', 'PASS', 'FAIL', 'SKIPPED'):
            b[k] += r[k]
        b['be'] += r['state'] == 'BUILD ERROR'
        b['crash'] += r['state'] in ('CRASH', 'NOT RUN')
    L = ['| Clause | Programs | Cases | PASS | FAIL | SKIPPED | BUILD ERROR | CRASH |', '|---|---|---|---|---|---|---|---|']
    T = dict(programs=0, total=0, PASS=0, FAIL=0, SKIPPED=0, be=0, crash=0)
    for c in sorted(by, key=ckey):
        b = by[c]
        L.append('| %s | %d | %d | %d | %d | %d | %d | %d |' % (c, b['programs'], b['total'], b['PASS'], b['FAIL'], b['SKIPPED'], b['be'], b['crash']))
        for k in T:
            T[k] += b[k]
    L.append('| **Total** | **%d** | **%d** | **%d** | **%d** | **%d** | **%d** | **%d** |' % (T['programs'], T['total'], T['PASS'], T['FAIL'], T['SKIPPED'], T['be'], T['crash']))
    L += ['', '## Cases not passing', '', '| Program | Case | Status | Message |', '|---|---|---|---|']
    for c in cases:
        if c['status'] != 'PASS':
            L.append('| %s | %s.%s | %s | %s |' % (c['program'], c['suite'], c['test'], c['status'], c['msg'].replace('\n', ' / ').replace('|', '/')[:400]))
    for r in per.values():
        if r['state']:
            L.append('| %s | - | %s | exit %s |' % (r['name'], r['state'], r['exit']))
    wtext(os.path.join(rd, 'results.md'), '\n'.join(L) + '\n')
    # section 2 skeleton: counts and HLC messages; Claude fills the judgment columns
    S = ['| Program \u00b7 cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |', '|---|---|---|---|---|']
    for p in progs:
        r = per[p['name']]
        cnt = r['state'] or '%d/%d' % (r['PASS'], r['total'])
        if r['SKIPPED']:
            cnt += ', %d skipped' % r['SKIPPED']
        if r['FAIL']:
            cnt += ', %d failed' % r['FAIL']
        msgs = [m for m in diag[p['name']] if 'PA5506' not in m]
        S.append('| %s \u00b7 %s | ? | ? | %s | ? |' % (p['name'], cnt, ' \u2022 '.join('`%s`' % m for m in msgs) if msgs else 'none'))
    wtext(os.path.join(rd, 'skeleton.md'), '\n'.join(S) + '\n')
    print('collected %s: %d programs, %d cases: PASS %d, FAIL %d, SKIPPED %d, BUILD ERROR %d, CRASH/NOT RUN %d'
          % (os.path.basename(rd), T['programs'], T['total'], T['PASS'], T['FAIL'], T['SKIPPED'], T['be'], T['crash']))
    print('wrote results.md, skeleton.md, cases.json, diag.json in', rd)


def cmd_full(a):
    cmd_programs(a)
    a.only = None
    cmd_build(a)
    cmd_run(a)
    a.from_dir = None
    cmd_collect(a)


def cmd_diff(a):
    runs = os.path.join(cdir(a), 'runs')
    names = sorted(n for n in os.listdir(runs) if os.path.isdir(os.path.join(runs, n)))
    new = a.new or (rtext(os.path.join(runs, 'latest')).strip() if os.path.exists(os.path.join(runs, 'latest')) else names[-1])
    old = a.old or [n for n in names if n < new][-1]
    O, N = os.path.join(runs, old), os.path.join(runs, new)
    L = ['# Changes from run %s to run %s (chapter %s)' % (old, new, a.chapter), '']
    po = {p['name']: p for p in jload(os.path.join(O, 'programs.json'), [])}
    pn = {p['name']: p for p in jload(os.path.join(N, 'programs.json'), [])}
    for n in sorted(set(pn) - set(po)):
        L.append('- NEW program: %s' % n)
    for n in sorted(set(po) - set(pn)):
        L.append('- REMOVED program: %s' % n)
    for n in sorted(set(po) & set(pn)):
        ch = [k for k in ('cpp', 'hlc', 'sv') if po[n]['hash'].get(k) != pn[n]['hash'].get(k)]
        if ch:
            L.append('- CHANGED files of %s: %s' % (n, ', '.join(ch)))
    ro, rn = jload(os.path.join(O, 'programs_result.json'), {}), jload(os.path.join(N, 'programs_result.json'), {})
    for n in sorted(set(ro) & set(rn)):
        a1 = (ro[n]['state'], ro[n]['PASS'], ro[n]['FAIL'], ro[n]['SKIPPED'], ro[n]['total'])
        b1 = (rn[n]['state'], rn[n]['PASS'], rn[n]['FAIL'], rn[n]['SKIPPED'], rn[n]['total'])
        if a1 != b1:
            L.append('- RESULT %s: %s -> %s (state, pass, fail, skipped, total)' % (n, a1, b1))
    co = {(c['program'], c['suite'], c['test']): c['status'] for c in jload(os.path.join(O, 'cases.json'), [])}
    cn = {(c['program'], c['suite'], c['test']): c['status'] for c in jload(os.path.join(N, 'cases.json'), [])}
    for k in sorted(set(co) | set(cn)):
        if co.get(k) != cn.get(k):
            L.append('- CASE %s %s.%s: %s -> %s' % (k[0], k[1], k[2], co.get(k, 'absent'), cn.get(k, 'absent')))
    do, dn = jload(os.path.join(O, 'diag.json'), {}), jload(os.path.join(N, 'diag.json'), {})
    for n in sorted(set(do) | set(dn)):
        x, y = do.get(n, []), dn.get(n, [])
        for m in y:
            if m not in x:
                L.append('- MESSAGE NEW in %s: `%s`' % (n, m))
        for m in x:
            if m not in y:
                L.append('- MESSAGE GONE in %s: `%s`' % (n, m))
    if len(L) == 2:
        L.append('No differences.')
    out = '\n'.join(L) + '\n'
    wtext(os.path.join(N, 'diff_from_%s.md' % old), out)
    print(out)


# ---------------------------------------------------------------- LRM

NOISE = re.compile(r'(Copyright \u00a9|All rights reserved|Authorized licensed use limited|IEEE Std 1800-2023|^\s*\d+\s*$|Downloaded on)')


def lrm_text(a, s):
    cache = os.path.join(a.evidence, 'lrm', 'lrm.txt')
    if not os.path.exists(cache):
        os.makedirs(os.path.dirname(cache), exist_ok=True)
        subprocess.run([s['pdftotext'], '-layout', s['lrm_pdf'], cache], check=True)
    return rtext(cache).splitlines()


def cmd_lrm(a):
    s = settings(a)
    lines = lrm_text(a, s)
    n = str(a.chapter)

    def heads(num):
        rx = re.compile(r'^\s{0,4}%s\.\s+[A-Z][A-Za-z]' % re.escape(num))
        return [i for i, l in enumerate(lines) if rx.match(l) and '...' not in l and not re.search(r'\s\d+\s*$', l)]
    starts = heads(n)
    if not starts:
        sys.exit('clause %s heading not found' % n)
    start = starts[0]
    ends = [i for i in heads(str(int(n) + 1)) if i > start]
    annex = [i for i, l in enumerate(lines) if i > start and re.match(r'^\s{0,4}Annex [A-Z]\s*$', l)]
    end = (ends or annex or [len(lines)])[0]
    body = [l.rstrip() for l in lines[start:end] if not NOISE.search(l)]
    cd = cdir(a)
    wtext(os.path.join(cd, 'lrm_clause.txt'), '\n'.join(body) + '\n')
    # Titles start with a capital, `$` ("$urandom"), a backtick ("`resetall") or a lowercase keyword
    # ("if-else constraints", "srandom()", "and, nand, nor, or, xor, and xnor gates",
    # "min:typ:max delays", "z values in UDP", "local:: scope resolution"); a lowercase title is
    # at most 8 plain words (letters, digits, '_', '-', ':', a trailing comma), with no period.
    # A title may also start with a digit-hyphen word ("2-state (two-value) and 4-state ...").
    sub = re.compile(r'^\s{0,4}(%s(?:\.\d+)+)\s+([A-Z$`].*|\d+-[a-z]\w*\b.*|[a-z][\w:-]*(?:\(\))?,?'
                     r'(?: [A-Za-z][\w:-]*(?:\(\))?,?){0,7})$' % re.escape(n))
    outline, req, cur, para = [], [], None, []
    kw = re.compile(r'\b(shall|shall not|may|must|cannot|can|illegal|error|warning|not allowed|only)\b')

    def flush():
        if not para:
            return
        txt = re.sub(r'\s+', ' ', ' '.join(para)).strip()
        for sen in re.split(r'(?<=[.;])\s+(?=[A-Z(])', txt):
            if kw.search(sen) and 20 < len(sen) < 700:
                req.append('  - ' + sen)
        para.clear()
    req.append('## %s (clause start, LRM text line %d)' % (lines[start].strip(), start + 1))
    for l in body[1:]:
        m = sub.match(l)
        if m and not re.search(r'\.{4,}', l):  # dot leaders, not "do...while"
            flush()
            outline.append('%s %s' % (m.group(1), m.group(2).strip()))
            req.append('## %s %s' % (m.group(1), m.group(2).strip()))
        elif not l.strip():
            flush()
        else:
            para.append(l.strip())
    flush()
    wtext(os.path.join(cd, 'lrm_outline.txt'), '\n'.join(outline) + '\n')
    wtext(os.path.join(cd, 'lrm_requirements.txt'), '\n'.join(req) + '\n')
    print('clause %s: LRM text lines %d-%d, %d subclauses, %d requirement sentences' % (n, start + 1, end, len(outline), sum(1 for r in req if r.startswith('  -'))))
    print('wrote lrm_clause.txt, lrm_outline.txt, lrm_requirements.txt in', cd)


# ---------------------------------------------------------------- inventory

LICENSE = re.compile(r'^\s*//\s*(Copyright|Use of this|license that|https://opensource|SPDX|$)')
ASSERT = re.compile(r'\b(EXPECT_|ASSERT_|GTEST_SKIP|FAIL\(|ADD_FAILURE)')
NULLGUARD = re.compile(r'^\s*ASSERT_(NE|TRUE)\((.*?)(,\s*nullptr)?\)\s*;\s*$')


def cmd_inventory(a):
    progs = load_programs(a, a.only)
    od = os.path.join(cdir(a), 'inventory')
    os.makedirs(od, exist_ok=True)
    sizes = []
    for p in progs:
        o = ['######## %s   target %s   clause %s' % (p['name'], p['target'], p['clause']), 'HLC: ' + p['hlc_args']]
        if p['sv_exists']:
            o.append('SV %s:' % os.path.basename(p['sv']))
            for i, l in enumerate(rtext(p['sv']).splitlines(), 1):
                if l.strip() and not LICENSE.match(l):
                    o.append('%3d| %s' % (i, l.rstrip()))
        src = rtext(p['cpp'])
        hdr = re.search(r'\*/\s*\n((?://.*\n)+)', src)
        if hdr:
            o.append('HDR:')
            o += ['   ' + x.strip() for x in hdr.group(1).splitlines()[:20]]
        for t in re.finditer(r'^TEST_F\((\w+),\s*(\w+)\)\s*\{', src, re.M):
            i, depth = t.end(), 1
            while depth and i < len(src):
                depth += {'{': 1, '}': -1}.get(src[i], 0)
                i += 1
            keep = []
            for st in re.split(r';\s*\n', src[t.end():i - 1]):
                s1 = re.sub(r'\s+', ' ', ' '.join(x.strip() for x in st.strip().splitlines()))
                if not ASSERT.search(s1) or (NULLGUARD.match(s1 + ';') and '<<' not in s1):
                    continue
                keep.append(re.sub(r'^.*?' + ASSERT.pattern, r'\1', s1)[:300])
            if 'getElaborated' in src[t.end():i - 1]:
                keep.insert(0, '[gated on getElaborated()]')
            o.append('  T %s: %s' % (t.group(2), ' || '.join(keep) if keep else '(only null-guards)'))
        txt = '\n'.join(o) + '\n'
        wtext(os.path.join(od, p['name'] + '.txt'), txt)
        sizes.append((p['name'], len(txt)))
    print('%d inventory files in %s, %d chars in all' % (len(sizes), od, sum(x[1] for x in sizes)))


# ---------------------------------------------------------------- HLC runs

def run_hlc(s, cwd, hlc_file, out, extra):
    os.makedirs(out, exist_ok=True)
    log = os.path.join(out, 'hlc.log')
    if os.path.exists(log):
        os.remove(log)  # HLC appends to an existing log, which shifts the dump's line numbers
    cmd = [hlc_exe(s), '-wd', cwd, '-o', out, '-f', hlc_file, '-nostdout'] + extra
    r = subprocess.run(cmd, cwd=cwd, env=env_with_hlc(s), capture_output=True, text=True, errors='replace', timeout=900)
    wtext(os.path.join(out, 'exit.txt'), str(r.returncode))
    log = os.path.join(out, 'hlc.log')
    return r.returncode, (diag_lines(rtext(log)) if os.path.exists(log) else ['(no hlc.log)'])


def cmd_dump(a):
    s = settings(a)
    progs = load_programs(a, [a.program])
    if not progs:
        sys.exit('unknown program %s' % a.program)
    p = progs[0]
    out = os.path.join(cdir(a), a.subdir, p['name'])
    code, msgs = run_hlc(s, p['dir'], p['hlc'], out, a.extra or [])
    print('exit %s; model dump and messages in %s' % (code, os.path.join(out, 'hlc.log')))
    print('\n'.join(msgs) if msgs else '0 errors, 0 warnings')


def cmd_repro(a):
    s = settings(a)
    rdir = os.path.join(cdir(a), 'repro')
    if a.action == 'new':
        for i in a.ids:
            d = os.path.join(rdir, i)
            os.makedirs(d, exist_ok=True)
            if not os.path.exists(os.path.join(d, i + '.sv')):
                wtext(os.path.join(d, i + '.sv'), 'module top;\n  // minimal repro: one construct per line, mark the control line\nendmodule\n')
            wtext(os.path.join(d, i + '.hlc'), '-wd . -timescale=1ns/1ns -d db %s.sv\n' % i)
            print('created', d)
        return
    ids = a.ids or sorted(os.path.basename(x) for x in glob.glob(os.path.join(rdir, '*')) if os.path.isdir(x))
    changed = 0
    for i in ids:
        d = os.path.join(rdir, i)
        code, msgs = run_hlc(s, d, os.path.join(d, i + '.hlc'), os.path.join(d, 'out'), [])
        cur = '\n'.join(['exit %s' % code] + msgs) + '\n'
        wtext(os.path.join(d, 'current.txt'), cur)
        base = os.path.join(d, 'baseline.txt')
        if a.baseline or not os.path.exists(base):
            wtext(base, cur)
            state = 'BASELINE SET'
        else:
            state = 'SAME' if rtext(base) == cur else 'CHANGED'
        changed += state == 'CHANGED'
        print('%-12s %s' % (state, i))
        if state != 'SAME' or a.verbose:
            for m in msgs or ['0 errors, 0 warnings']:
                print('      ', m[:240])
    print('%d repros, %d changed since their baseline' % (len(ids), changed))


# ---------------------------------------------------------------- docs

def sid(i):
    return '.' + i.split('.')[-1] if i else ''


def doc_root(files):
    """Parse saved reads of one doc tab and merge their pages. A big read stops at a
    <gap cap='true' from=.../> (inside a table, or at the top level) and its reply names the
    read that continues it (`next`); save each page and pass them all, in order."""
    roots = []
    for f in files:
        raw = rtext(f)
        xml = raw
        if raw.lstrip().startswith('{'):
            j, _ = json.JSONDecoder().raw_decode(raw.lstrip())
            xml = j.get('data', j).get('xml', '')
        roots.append(ET.fromstring(xml))
    base = roots[0]
    for r in roots[1:]:
        byid = {sid(e.get('id')): e for e in base.iter() if e.get('id')}
        par = sid(r.get('parent'))
        if par in byid:  # a page of one container (a table): its rows go into that container
            tgt = byid[par]
            src = next((e for e in r if sid(e.get('id')) == par), r)
        else:  # a top-level page
            tgt, src = base, r
        for g in [g for g in tgt if g.tag == 'gap']:
            tgt.remove(g)
        have = {sid(x.get('id')): x for x in tgt if x.get('id')}
        for c in list(src):
            if c.tag == 'gap' and c.get('cap') != 'true':
                continue  # stands for blocks an earlier page already holds
            old = have.get(sid(c.get('id'))) if c.get('id') else None
            if old is None:
                tgt.append(c)
            elif open_gaps(old) and not open_gaps(c):
                # an earlier page cut this block (a table) short; this page holds it whole
                tgt[list(tgt).index(old)] = c
    return base


def doc_text(e):
    return ''.join(''.join(t.itertext()) for t in e.iter('text'))


def open_gaps(root):
    return [g.get('from') for g in root.iter('gap') if g.get('cap') == 'true']


def cmd_doc2txt(a):
    root = doc_root(a.file)

    def inl(t):
        r = t.text or ''
        for c in t:
            v = ''.join(c.itertext())
            if c.tag == 'code':
                v = '`' + v + '`'
            elif c.tag == 'bold':
                v = '**' + v + '**'
            elif c.tag == 'italic':
                v = '*' + v + '*'
            elif c.tag == 'mention':
                v = '@' + (c.get('label') or c.get('name') or 'mention')
            r += v + (c.tail or '')
        return r

    def txt(e):
        if e.tag == 'list':
            return ' '.join('- ' + txt(li) for li in e)
        return ''.join(inl(t) for t in e.iter('text'))
    out = []
    for b in root:
        if b.tag == 'table':
            out.append('[TABLE %s h=%s]' % (b.get('id'), b.get('h')))
            for r in b:
                if r.tag == 'gap':
                    out.append('  [gap %s, read continues from %s]' % (r.get('blocks'), r.get('from')))
                elif r.tag == 'row':
                    out.append('  %s: | ' % r.get('id') + ' | '.join(' / '.join(txt(p) for p in c) for c in r.findall('cell')) + ' |')
        elif b.tag == 'gap':
            out.append('[gap %s, read continues from %s]' % (b.get('blocks'), b.get('from')))
        else:
            lvl = b.get('heading')
            out.append('[%s%s %s h=%s] %s' % (b.tag, (' h' + lvl) if lvl else '', b.get('id'), b.get('h'), txt(b)))
    if open_gaps(root):
        sys.stderr.write('INCOMPLETE read: %d gap(s). Read on with the reply\'s `next` payload, save each page and pass all files.\n' % len(open_gaps(root)))
    res = '\n'.join(out) + '\n'
    if a.out:
        wtext(a.out, res)
        print('wrote %s (%d chars)' % (a.out, len(res)))
    else:
        sys.stdout.write(res)


NAME_TOKEN = re.compile(r'(?<![\w.])\d+(?:\.\d+)+[_-]+[A-Za-z][\w.-]*')
STATUSES = ('Partially supported', 'Not supported', 'Not tested', 'Not applicable', 'UNVERIFIED', 'Supported')


def status_of(cell):
    return next((s for s in STATUSES if cell.startswith(s)), cell)


def plain_text(e):
    """Text outside code spans: underscores inside code are not abbreviations."""
    return ''.join(''.join(t.itertext()) for t in e.iter('text') if t.find('code') is None)


def cmd_lint(a):
    """Print the numbers the verdict and section intros must quote, and flag the defects a
    review of earlier reports found. Exit code 1 when something is flagged."""
    root = doc_root(a.file)
    progs = load_programs(a)
    names = {p['name'] for p in progs}
    N = str(a.chapter)
    flags = []
    if open_gaps(root):
        flags.append('the read is incomplete (gaps from %s): read on with `next` and pass every page'
                     % ', '.join(open_gaps(root)))
    # tables after each level-2 heading "<k>. ..."
    sec, cur = {}, None
    for b in root:
        if b.tag == 'paragraph' and b.get('heading') == '2':
            m = re.match(r'\s*(\d+)\.', doc_text(b))
            cur = m.group(1) if m else None
        elif b.tag == 'table' and cur and cur not in sec:
            sec[cur] = b

    def rows(t):
        return [(r.get('id'), [doc_text(c).strip() for c in r.findall('cell')]) for r in t.findall('row')
                if r.find('cell') is not None and r.find('cell').get('header') != 'true']

    def fmt(c):
        return ', '.join('%d %s' % (n, s) for s, n in c.most_common())
    if '1' in sec:
        inside, outside = collections.Counter(), collections.Counter()
        for rid, c in rows(sec['1']):
            (inside if c[0] == N or c[0].startswith(N + '.') else outside)[status_of(c[-1])] += 1
            listed = {t.rstrip('.,;:)') for t in NAME_TOKEN.findall(c[2] if len(c) > 2 else '')} & names
            if len(listed) > 5:
                flags.append('section 1 row %s lists %d programs (at most 5)' % (rid, len(listed)))
        print('section 1: %d requirements of clause %s: %s' % (sum(inside.values()), N, fmt(inside)))
        if outside:
            print('  + %d row(s) outside clause %s, not counted: %s' % (sum(outside.values()), N, fmt(outside)))
    else:
        flags.append('no section 1 table found')
    if '5' in sec:
        c5 = collections.Counter(status_of(c[-1]) for _, c in rows(sec['5']))
        print('section 5: %d subclauses: %s' % (sum(c5.values()), fmt(c5)))
    if '2' in sec:
        seen = [re.sub(r'\s*\(.*\)$', '', c[0].split('\u00b7')[0].strip()) for _, c in rows(sec['2'])]
        print('section 2: %d rows for %d programs' % (len(seen), len(names)))
        for n in sorted(names - set(seen)) if not open_gaps(root) else []:
            flags.append('section 2 has no row for %s' % n)
        for n in sorted(set(seen) - names):
            flags.append('section 2 row %s is not a program of programs.json' % n)
        for n in sorted({n for n in seen if seen.count(n) > 1}):
            flags.append('section 2 lists %s more than once' % n)
    # cell text: abbreviated names, shorthand, unknown program names, stray italics
    for t in root.iter('table'):
        for r in t.findall('row'):
            for c in r.findall('cell'):
                s, ps = doc_text(c).strip(), plain_text(c)
                if re.search(r'\d\.{3}|_\.{3}|\.{3}_|\u2026', ps) or re.search(r'(^|[\s\u2022,])_[a-z]', ps):
                    flags.append('row %s: abbreviated program name in "%s"' % (r.get('id'), s[:80]))
                if re.match(r'(Same|As above|Ditto)\b', s) and not any(n in s for n in names):
                    flags.append('row %s: cell "%s" depends on another row; make it stand alone' % (r.get('id'), s[:60]))
                for m in NAME_TOKEN.finditer(s):
                    tok = m.group(0).rstrip('.,;:)')
                    if (s[m.end():].lstrip('`')[:1] in ('*', '/') or tok in names
                            or tok.endswith(('.sv', '.hlc', '.cpp', '.txt', '.log'))):
                        continue
                    flags.append('row %s: "%s" is not a program name' % (r.get('id'), tok))
    for p in root.iter('paragraph'):
        for it in p.iter('italic'):
            flags.append('block %s: italic "%s" (an _ or * in a name read as markdown?)' % (p.get('id'), ''.join(it.itertext())[:50]))
    # repro count
    rdir = os.path.join(cdir(a), 'repro')
    nrep = len([d for d in os.listdir(rdir) if os.path.isdir(os.path.join(rdir, d))]) if os.path.isdir(rdir) else 0
    print('repro folders: %d' % nrep)
    for m in re.finditer(r'(\d+) repros', ' '.join(doc_text(b) for b in root)):
        if int(m.group(1)) != nrep:
            flags.append('the doc says "%s", but repro/ holds %d' % (m.group(0), nrep))
    for f in dict.fromkeys(flags):
        print('FLAG', f)
    print('%d flag(s)' % len(set(flags)))
    sys.exit(1 if flags else 0)


# ---------------------------------------------------------------- export

def lf_sha1(p):
    """sha1 of a file with CRLF read as LF: the same on Windows and Linux checkouts."""
    if not p or not os.path.exists(p):
        return ''
    with open(p, 'rb') as f:
        return hashlib.sha1(f.read().replace(b'\r\n', b'\n')).hexdigest()[:12]


def public_text(s, suite):
    """Text fit for the public repository: the suite path cut to a relative one, any other
    local path replaced by <local path>."""
    s = str(s)
    for v in {suite, suite.replace('\\', '/'), suite.replace('/', '\\')}:
        s = re.sub(re.escape(v) + r'[\\/]?', '', s, flags=re.I)
    s = re.sub(r'\b[A-Za-z]:[\\/][^\s:\'"]*', '<local path>', s)
    return re.sub(r'(?<![\w.])/(home|Users|tmp)/[^\s:\'"]*', '<local path>', s)


def cmd_export(a):
    """Copy one run snapshot into the repository's coverage pages: the results the page is
    computed from, with local paths removed, and the chapter's repros."""
    s = settings(a)
    rd = run_dir(a)
    stamp = os.path.basename(rd)
    suite = s['suite']
    to = a.to or os.path.join(suite, 'docs', 'coverage', 'chapters', 'chapter-%s' % a.chapter)
    progs = jload(os.path.join(rd, 'programs.json'))
    per = jload(os.path.join(rd, 'programs_result.json'))
    if progs is None or per is None:
        sys.exit('%s has no programs.json or programs_result.json: run `cov.py collect` first.' % rd)
    apply_clause_map(a, progs)

    def rel(p):
        return os.path.relpath(p, suite).replace('\\', '/') if p else ''
    out, changed = [], []
    for p in progs:
        h = {}
        for k in ('cpp', 'hlc', 'sv'):
            if p.get(k) and sha1(p[k]) != p['hash'].get(k):
                changed.append('%s (%s)' % (p['name'], rel(p[k])))
            h[k] = lf_sha1(p.get(k))
        out.append(dict(name=p['name'], target=p['target'], clause=p['clause'], clause_named=p.get('clause_named', p['clause']),
                        path=rel(p['dir']), cpp=rel(p['cpp']), hlc=rel(p['hlc']), sv=rel(p['sv']),
                        hlc_args=public_text(p['hlc_args'], suite), should_fail=p.get('should_fail', ''),
                        defines=p.get('defines', ''), numbered=p.get('numbered', False), hash=h))
    if changed and not a.force:
        sys.exit('These files changed since the run, so the run no longer describes the checkout:\n  %s\n'
                 'Run the chapter again (`cov.py full`), or pass --force to export anyway.' % '\n  '.join(changed))
    info = jload(os.path.join(rd, 'run_info.json'), {})
    commit = (info.get('suite_commit') or [''])[0].split()
    hlcv = ' '.join(info.get('hlc_version') or ['?'])
    m = re.search(r'(\d+\.\d+(\.\d+)?)', hlcv)
    os.makedirs(os.path.join(to, 'run'), exist_ok=True)
    jsave(os.path.join(to, 'run', 'info.json'), dict(
        stamp=stamp, date=info.get('date', ''), os=info.get('os', ''),
        suite_commit=commit[0] if commit else '?', suite_commit_date=commit[1] if len(commit) > 1 else '',
        hlc_version=m.group(1) if m else public_text(hlcv, suite), programs=len(out)))
    jsave(os.path.join(to, 'run', 'programs.json'), out)
    jsave(os.path.join(to, 'run', 'results.json'), per)
    cases = [dict(c, msg=public_text(c.get('msg', ''), suite)) for c in jload(os.path.join(rd, 'cases.json'), [])
             if c['status'] != 'PASS']
    jsave(os.path.join(to, 'run', 'cases.json'), cases)
    diag = {k: [public_text(m, suite) for m in v] for k, v in jload(os.path.join(rd, 'diag.json'), {}).items()}
    jsave(os.path.join(to, 'run', 'diag.json'), diag)
    nrep = 0
    rdir = os.path.join(cdir(a), 'repro')
    if not a.no_repro and os.path.isdir(rdir):
        for i in sorted(os.listdir(rdir)):
            src = os.path.join(rdir, i)
            if not os.path.isdir(src):
                continue
            dst = os.path.join(to, 'repro', i)
            os.makedirs(dst, exist_ok=True)
            for f in glob.glob(os.path.join(src, '*.sv')) + glob.glob(os.path.join(src, '*.hlc')) + [os.path.join(src, 'baseline.txt')]:
                if os.path.exists(f):
                    wtext(os.path.join(dst, os.path.basename(f)), public_text(rtext(f), suite))
            nrep += 1
    print('exported run %s of chapter %s to %s: %d programs, %d cases not passing, %d repros'
          % (stamp, a.chapter, to, len(out), len(cases), nrep))
    print('Set `run: %s` in report.yaml once its rows are judged against this run, then run '
          '`python docs/coverage/tools/covsite.py validate -c %s`.' % (stamp, a.chapter))


# ---------------------------------------------------------------- main

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('-e', '--evidence', required=True, help='evidence root folder (settings.json, chapter-N/)')
    sp = ap.add_subparsers(dest='cmd', required=True)

    def sub(name, fn, chapter=True):
        p = sp.add_parser(name)
        if chapter:
            p.add_argument('-c', '--chapter', required=True)
        p.set_defaults(fn=fn)
        return p
    p = sub('init', cmd_init, chapter=False)
    p.add_argument('--suite', required=True)
    p.add_argument('--build', required=True)
    p.add_argument('--hlc', required=True)
    p.add_argument('--lrm-pdf', required=True)
    p.add_argument('--ninja', default='ninja')
    p.add_argument('--pdftotext', default='pdftotext')
    sub('programs', cmd_programs)
    for n, fn in (('build', cmd_build), ('run', cmd_run)):
        p = sub(n, fn)
        p.add_argument('--only', nargs='*')
        p.add_argument('--run')
        p.add_argument('--timeout', type=int, default=1200)
    p = sub('collect', cmd_collect)
    p.add_argument('--run')
    p.add_argument('--from-dir', help='import an older run folder (*.xml, *.log, *.exit) as a new snapshot')
    p.add_argument('--name', help='name of the snapshot that --from-dir creates')
    p = sub('full', cmd_full)
    p.add_argument('--timeout', type=int, default=1200)
    p = sub('diff', cmd_diff)
    p.add_argument('--old')
    p.add_argument('--new')
    sub('lrm', cmd_lrm)
    p = sub('inventory', cmd_inventory)
    p.add_argument('--only', nargs='*')
    p = sub('dump', cmd_dump)
    p.add_argument('program')
    p.add_argument('--subdir', default='hlc')
    p.add_argument('--extra', nargs=argparse.REMAINDER, help='extra HLC options, such as +define+X')
    p = sub('repro', cmd_repro)
    p.add_argument('action', choices=['new', 'run'])
    p.add_argument('ids', nargs='*')
    p.add_argument('--baseline', action='store_true', help='record the current messages as the baseline')
    p.add_argument('-v', '--verbose', action='store_true')
    p = sub('doc2txt', cmd_doc2txt, chapter=False)
    p.add_argument('file', nargs='+', help='saved read(s); pass every page of a capped read, in order')
    p.add_argument('-o', '--out')
    p = sub('lint', cmd_lint)
    p.add_argument('file', nargs='+', help='saved read(s) of the report tab, every page, in order')
    p = sub('export', cmd_export)
    p.add_argument('--run', help='run snapshot to export (default: the latest)')
    p.add_argument('--to', help='target folder (default: <suite>/docs/coverage/chapters/chapter-N)')
    p.add_argument('--no-repro', action='store_true', help='do not copy the repros')
    p.add_argument('--force', action='store_true', help='export even if test files changed since the run')
    a = ap.parse_args()
    if getattr(a, 'evidence', None):
        a.evidence = os.path.abspath(a.evidence)  # repro runs chdir into each repro folder
    a.fn(a)


if __name__ == '__main__':
    main()
