"""repros.py - run the chapter reports' repros with an HLC install and compare their messages.

Each finding of a chapter report that is a bug in HLC was shown with a minimal repro:
docs/coverage/chapters/chapter-N/repro/<id>/ holds its source (<id>.sv, includes, lib.map), the
command file <id>.hlc and baseline.txt, the messages HLC printed when the baseline was recorded
("exit <code>" then one line per message, file names left out). Most of these bugs are not covered by
a test of the suite, so a fix in HLC shows up only here.

  python repros.py --hlc <HLC install> [-c N ...] [--id rNN ...]          # SAME / CHANGED per repro
  python repros.py --hlc <HLC install> --baseline --hlc-commit <sha>       # record the baselines

A CHANGED repro means HLC behaves differently now: open its finding in report.yaml and judge it again
(fixed, partly fixed, or a different message for the same bug). build/repros/changed.md lists the
changed ones with their old and new messages; build/repros/chapter-N/<id>/ holds HLC's output.
--baseline writes every baseline.txt from this run and records the HLC build in repros.json; review
the diff before committing it.
"""
import argparse, concurrent.futures, datetime, difflib, json, os, re, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]          # docs/coverage
CHAPTERS = ROOT / 'chapters'
OUT = ROOT / 'build' / 'repros'
INFO = ROOT / 'repros.json'

DIAG = re.compile(r'\[(FTL|FAT|ERR|SNT|WRN|NTE):([A-Z]+\d+)\]\s*(.*)')


def clean_diag(line):
    line = re.sub(r'\$(Source|Scratch)\d*/[^:\s]*?\.s?vh?:', '', line)
    return line.strip()


# Notes HLC prints for every design (which modules are top level): not part of what a repro shows.
SKIP_EVENTS = ('TopLevelModule', 'MultipleTopLevelModules')


def skipped_codes(install):
    """The codes ("EL4020") of SKIP_EVENTS in the install's event table."""
    p = Path(install) / 'share' / 'hldb' / 'events.json'
    if not p.exists():
        return set()
    t = json.loads(p.read_text(encoding='utf-8'))
    prefix = {c['name']: c['prefix'] for c in t['categories']}
    return {'%s%04d' % (prefix[e['category']], e['code']) for e in t['events'] if e['name'] in SKIP_EVENTS}


SKIP = set()


def diag_lines(text):
    """One line per HLC message, without file names. HLC prints a message's later lines (a second
    position, context notes) indented under it, each ending with "," and the last with "."; they are
    joined with ", " and the line ends with ".". The [debug] lines of a debug build are left out, so
    a baseline does not depend on the kind of build."""
    out, seen = [], set()
    lines = text.splitlines()
    i = 0
    while i < len(lines):
        m = DIAG.search(lines[i])
        i += 1
        if not m or m.group(2) in SKIP:
            continue
        parts = [m.group(0).strip()]
        while i < len(lines) and lines[i][:1].isspace() and lines[i].strip() and not DIAG.search(lines[i]):
            s = lines[i].strip()
            if s.startswith('^') and len(parts) > 1:
                parts.pop()                            # a syntax error's source line and caret: the repro shows it
            elif not s.startswith('[debug]'):
                parts.append(s)
            i += 1
        msg = ', '.join(p.rstrip(',.') for p in parts) + '.'
        l = clean_diag(msg)
        if l not in seen:
            seen.add(l)
            out.append(l)
    return out


def hlc_exe(install):
    for n in ('hlc.exe', 'hlc'):
        p = Path(install) / 'bin' / n
        if p.exists():
            return p
    sys.exit('hlc not found under %s' % (Path(install) / 'bin'))


def run_one(install, ch, d):
    out = OUT / ch / d.name
    out.mkdir(parents=True, exist_ok=True)
    log = out / 'hlc.log'
    if log.exists():
        log.unlink()                                   # HLC appends to an existing log
    env = dict(os.environ)
    env['PATH'] = os.pathsep.join([str(Path(install) / 'bin'), str(Path(install) / 'lib'), env.get('PATH', '')])
    cmd = [str(hlc_exe(install)), '-wd', str(d), '-o', str(out), '-f', str(d / (d.name + '.hlc')), '-nostdout']
    try:
        r = subprocess.run(cmd, cwd=str(d), env=env, capture_output=True, text=True, errors='replace', timeout=900)
        code = str(r.returncode)
    except subprocess.TimeoutExpired:
        code = 'timeout'
    msgs = diag_lines(log.read_text(encoding='utf-8', errors='replace')) if log.exists() else ['(no hlc.log)']
    cur = '\n'.join(['exit %s' % code] + msgs) + '\n'
    (out / 'current.txt').write_text(cur, encoding='utf-8', newline='\n')
    return cur


def repro_dirs(chapters, ids):
    for c in sorted(CHAPTERS.glob('chapter-*'), key=lambda p: int(p.name.split('-')[1])):
        if chapters and int(c.name.split('-')[1]) not in chapters:
            continue
        for d in sorted((c / 'repro').glob('*')):
            if d.is_dir() and (d / (d.name + '.hlc')).exists():
                if not ids or any(d.name == i or d.name.startswith(i + '_') for i in ids):
                    yield c.name, d


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--hlc', required=True, help='HLC install folder (holds bin/ and lib/)')
    ap.add_argument('-c', '--chapter', type=int, nargs='*', help='chapters (default: all)')
    ap.add_argument('--id', nargs='*', help='repro ids (r05 or r05_name)')
    ap.add_argument('--baseline', action='store_true', help='write baseline.txt from this run')
    ap.add_argument('--hlc-commit', help='the HLC commit the install was built from (recorded with --baseline)')
    ap.add_argument('-j', '--jobs', type=int, default=max(1, (os.cpu_count() or 2) // 2))
    a = ap.parse_args()
    SKIP.update(skipped_codes(a.hlc))

    todo = list(repro_dirs(a.chapter, a.id))
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as pool:
        results = list(pool.map(lambda x: (x[0], x[1], run_one(a.hlc, *x)), todo))

    changed, counts = [], {'SAME': 0, 'CHANGED': 0, 'NEW': 0}
    for ch, d, cur in results:
        base = d / 'baseline.txt'
        old = base.read_text(encoding='utf-8') if base.exists() else None
        state = 'NEW' if old is None else 'SAME' if old.replace('\r\n', '\n') == cur else 'CHANGED'
        counts[state] += 1
        if state != 'SAME':
            changed.append((ch, d.name, old or '', cur))
            print('%-8s %s/%s' % (state, ch, d.name))
        if a.baseline:
            base.write_text(cur, encoding='utf-8', newline='\n')

    md = ['# Repros whose messages changed', '', 'HLC: %s' % a.hlc, '']
    for ch, rid, old, cur in changed:
        md += ['## %s/%s' % (ch, rid), '', '```diff']
        md += list(difflib.unified_diff(old.splitlines(), cur.splitlines(), 'baseline', 'now', lineterm='', n=0))[2:]
        md += ['```', '']
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'changed.md').write_text('\n'.join(md), encoding='utf-8')

    if a.baseline:
        install = Path(a.hlc)
        dll = next((p for p in (install / 'bin').glob('hlc*') if p.suffix in ('.dll', '.so', '.dylib', '.exe', '')), None)
        info = {
            'hlc_version': next((l.split(':', 1)[1].strip() for l in
                                 (install / 'share' / 'hlc' / 'build-info.txt').read_text(encoding='utf-8').splitlines()
                                 if l.startswith('Version:')), '?') if (install / 'share/hlc/build-info.txt').exists() else '?',
            'hlc_commit': a.hlc_commit or '?',
            'hlc_built': datetime.datetime.fromtimestamp(dll.stat().st_mtime).strftime('%Y-%m-%d') if dll else '?',
            'recorded': datetime.date.today().isoformat(),
            'repros': len(results) if not (a.chapter or a.id) else (json.loads(INFO.read_text()).get('repros') if INFO.exists() else len(results)),
        }
        INFO.write_text(json.dumps(info, indent=1) + '\n', encoding='utf-8', newline='\n')
    print('%d repros: %d same, %d changed, %d without a baseline%s; see %s' % (
        len(results), counts['SAME'], counts['CHANGED'], counts['NEW'],
        ' (baselines written)' if a.baseline else '', OUT / 'changed.md'))


if __name__ == '__main__':
    main()
