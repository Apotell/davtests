"""Search every test for the items of Annexes B (keywords), C (deprecated constructs), D (optional system tasks),
E (optional directives) and G (std package methods).

The sources searched are the ones HLC wrote after preprocessing (-writepp, golden/pp), with comments and strings
removed, and the library map files named with -map. Usage: python items.py <part> <parts>, then python items.py merge
"""
import collections, gzip, json, re, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
V2, REPO = HERE.parent, HERE.parents[3]
CMT = re.compile(r'//[^\n]*|/\*.*?\*/|"""(?:\\.|.)*?"""|"(?:\\.|[^"\\\n])*"', re.S)
WORD = re.compile(r'\\\S+|[`$]?[A-Za-z_][\w$]*')
KW = sorted(set(open(REPO / 'scripts/reserved_keywords.txt').read().split()))
D = {'D.2': ['$countdrivers'], 'D.3': ['$getpattern'], 'D.4': ['$input'], 'D.5': ['$key', '$nokey'], 'D.6': ['$list'],
     'D.7': ['$log', '$nolog'], 'D.8': ['$reset', '$reset_count', '$reset_value'], 'D.9': ['$save', '$restart', '$incsave'],
     'D.10': ['$scale'], 'D.11': ['$scope'], 'D.12': ['$showscopes'], 'D.13': ['$showvars'], 'D.14': ['$sreadmemb', '$sreadmemh']}
EDIR = {'E.2': '`default_decay_time', 'E.3': '`default_trireg_strength', 'E.4': '`delay_mode_distributed',
        'E.5': '`delay_mode_path', 'E.6': '`delay_mode_unit', 'E.7': '`delay_mode_zero'}
CRX = {'C.2.2': r'\$sampled\s*\((?:[^()]|\([^()]*\))*,\s*@', 'C.2.3': r'\.\s*ended\b(?!\s*\()', 'C.2.6': r'\bList\s*#\s*\(|\bList_Iterator\b',
       'C.2.8': r'\bbind\s*(?:[-+*/%<>=!&|^~]{1,3})\s*function\b', 'C.4.1': r'\bdefparam\b', 'C.4.2 assign': None, 'C.4.2 deassign': r'\bdeassign\b'}
CLS = {'semaphore': 'new put get try_get', 'mailbox': 'new num put try_put get try_get peek try_peek',
       'process': 'self status kill await suspend resume srandom get_randstate set_randstate', 'weak_reference': 'new get clear get_id'}


def checker_always(t):
    return any(re.search(r'\balways\b', m) for m in re.findall(r'\bchecker\b(.*?)\bendchecker\b', t, re.S))


def proc_assign(t):
    """'assign' as a statement: inside initial/always/task/function bodies; found as 'assign' after begin, ';' or ')'
    within a procedural block."""
    for m in re.finditer(r'\b(?:initial|always(?:_\w+)?|final|task|function)\b(.*?)(?=\b(?:initial|always(?:_\w+)?|final|endmodule|endtask|endfunction|module|specify)\b)', t, re.S):
        body = m.group(1)
        if re.search(r'\bbegin\b', body) and re.search(r'\bbegin\b(?:(?!\bend\b).)*\bassign\b', body, re.S):
            return True
        if re.match(r'\s*(?:@\s*(?:\([^)]*\)|\*|\w+)|#\s*\S+)?\s*assign\b', body):
            return True
    return False


def methods(t):
    """Std-package methods called: variables declared with the class (or an alias of it), and static calls."""
    out = set()
    for c, ms in CLS.items():
        if not re.search(r'\b%s\b' % c, t):
            continue
        out.add((c, '(declared)'))
        names = {c} | set(re.findall(r'\btypedef\s+(?:std\s*::\s*)?%s\s*(?:#\s*\([^;]*?\))?\s*(\w+)\s*;' % c, t))
        alt = '|'.join(map(re.escape, names))
        var = set()
        for m in re.finditer(r'(?<![\w$:.])(?:std\s*::\s*)?(?:%s)\s*(?:#\s*\((?:[^()]|\([^()]*\))*\))?\s+([^;(){}]*?(?:=\s*new\b[^;]*)?)\s*[;)]' % alt, t):
            for d in re.split(r',(?![^(\[]*[)\]])', m.group(1)):
                v = re.match(r'\s*([A-Za-z_]\w*)', d)
                if v and v.group(1) not in ('new', 'extends', 'function', 'task'):
                    var.add(v.group(1))
                    if re.search(r'=\s*new\b', d):
                        out.add((c, 'new'))
        for m in ms.split():
            if c == 'process' and m == 'self' and re.search(r'\bprocess\s*::\s*self\b', t):
                out.add((c, m))
            for v in var:
                if m == 'new' and re.search(r'\b%s\s*(?:\[[^\]]*\])?\s*=\s*new\b' % re.escape(v), t):
                    out.add((c, m))
                elif m != 'new' and re.search(r'\b%s\s*(?:\[[^\]]*\])?\s*\.\s*%s\b' % (re.escape(v), m), t):
                    out.add((c, m))
    if re.search(r'\bstd\s*::\s*randomize\b', t):
        out.add(('randomize', 'std::randomize'))
    return sorted(out)


def scan(tests):
    out = {}
    for t in tests:
        f = V2 / 'golden/pp' / (t.replace('/', '__') + '.gz')
        raw = gzip.open(f, 'rt', encoding='utf-8', errors='surrogateescape').read() if f.exists() else ''
        txt = CMT.sub(' ', raw)
        cmd = ' '.join(p.read_text(encoding='utf-8', errors='replace') for p in (REPO / 'hlc' / t).glob('*.hlc')).split()
        wd = REPO / 'hlc' / t
        maps = ''
        for i, a in enumerate(cmd[:-1]):
            if a == '-wd':
                wd = (REPO / 'hlc' / t / cmd[i + 1]).resolve() if not cmd[i + 1].startswith('$') else wd
            elif a == '-map' and (wd / cmd[i + 1]).is_file():
                maps += CMT.sub(' ', (wd / cmd[i + 1]).read_text(encoding='utf-8', errors='replace')) + '\n'
        words = set(WORD.findall(txt)) | set(WORD.findall(maps))
        out[t] = {'pp': f.exists(), 'kw': sorted(words & set(KW)), 'sys': sorted(words & {x for v in D.values() for x in v}),
                  'dir': sorted(words & set(EDIR.values())), 'maps': bool(maps), 'mapkw': sorted(set(WORD.findall(maps)) & set(KW)),
                  'inc': bool(re.search(r'-incdir\b', maps)), 'C': [k for k, r in CRX.items() if r and re.search(r, txt, re.S)] +
                  (['C.2.7'] if 'checker' in words and checker_always(txt) else []) +
                  (['C.4.2 assign'] if 'assign' in words and proc_assign(txt) else []), 'G': methods(txt),
                  'opts': [a for a in cmd if re.match(r'[-+]sv_', a)]}
    return out


if __name__ == '__main__':
    tests = [l.strip() for l in open(V2 / 'tests_new.txt', encoding='utf-8') if l.strip()]
    if sys.argv[1] != 'merge':
        part, parts = int(sys.argv[1]), int(sys.argv[2])
        r = scan(tests[part::parts])
        json.dump(r, open(HERE / ('items.%d.json' % part), 'w'))
        print(part, len(r), 'tests,', sum(x['pp'] for x in r.values()), 'with a preprocessed source')
        sys.exit()
    I = {}
    for f in HERE.glob('items.[0-9]*.json'):
        I.update(json.load(open(f)))
    L = {}
    for f in (V2 / 'data').glob('logs.*.json'):
        L.update(json.load(open(f)))
    G = json.load(open(V2 / 'gtest/gtest.json'))
    cpp = collections.defaultdict(list)
    for k, r in G.items():
        cpp[r['test']].append(r)
    size = {t: (V2 / 'golden/pp' / (t.replace('/', '__') + '.gz')).stat().st_size if I[t]['pp'] else 0 for t in I}

    def errs(t):
        return sum(n for k, n in L[t]['count'].items() if k[:3] in ('FTL', 'SNT', 'ERR'))

    def row(hits):
        ok = sorted((t for t in hits if not errs(t)), key=lambda t: size[t])
        prog = [t for t in ok if t in cpp]
        chap = [t for t in prog if re.match(r'Google/chapter-\d+/', t)]
        bad = sorted((t for t in hits if errs(t)), key=lambda t: (any(k.startswith('SNT') for k in L[t]['count']), size[t]))
        return {'tests': len(hits), 'clean': len(ok), 'cpp_clean': len(prog), 'chapter_clean': len(chap),
                'ex_chapter': chap[:4], 'ex_cpp': prog[:4], 'ex': ok[:4], 'ex_bad': bad[:4]}
    res = {'B': {k: row([t for t in I if k in I[t]['kw']]) for k in KW}}
    res['C'] = {k: row([t for t in I if k in I[t]['C']]) for k in list(CRX) + ['C.2.7']}
    res['D'] = {x: row([t for t in I if x in I[t]['sys']]) for v in D.values() for x in v}
    res['E'] = {x: row([t for t in I if x in I[t]['dir']]) for x in EDIR.values()}
    res['G'] = {c + ' ' + m: row([t for t in I if [c, m] in [list(g) for g in I[t]['G']]])
                for c, ms in list(CLS.items()) + [('randomize', 'std::randomize')] for m in ['(declared)'] + ms.split()}
    res['info'] = {'no_pp': [t for t in I if not I[t]['pp']], 'maps': [t for t in I if I[t]['maps']],
                   'incdir': [t for t in I if I[t]['inc']], 'sv_opts': [t for t in I if I[t]['opts']]}
    json.dump(res, open(HERE / 'items.json', 'w'), indent=1)
    for g in 'BCDEG':
        print(g, len(res[g]), 'items; used by a test without errors:', sum(1 for r in res[g].values() if r['clean']),
              '| in a C++ program without errors:', sum(1 for r in res[g].values() if r['cpp_clean']),
              '| only in tests with errors:', [k for k, r in res[g].items() if r['tests'] and not r['clean']],
              '| nowhere:', [k for k, r in res[g].items() if not r['tests']])
    print({k: (v if len(v) < 12 else len(v)) for k, v in res['info'].items()})
