"""Which Annex A productions the tests use, measured on the syntax trees HLC prints (-d ast).

A production counts as used when, in a test without a syntax error,
  node     the tree has a node of the production's name, or of the name(s) in RENAMED (HLC spells some
           productions differently: list_of_x is X_list, tokens stand for productions that only list keywords), or
  implied  a used production cannot be written without it: it stands outside [ ], { } in every alternative, or
  text     the tree does not tell it apart, and a search of the sources (bytext.py, bytext2.py) finds it in a file
           without a syntax error, or a library map file given with -map holds it, or
  elsewhere  only a test with syntax errors holds it, and none of them is on its line (ELSEWHERE, checked by hand).
Writes annex_a.json: per production and per subclause the uses, tests, C++ programs and chapter programs.
"""
import collections, glob, json, re, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
P = json.load(open(HERE / 'productions.json'))
prods, heads = P['productions'], P['heads']
L = {}
for f in glob.glob(str(HERE.parent / 'data/logs.*.json')):
    L.update(json.load(open(f)))
L = {t: o for t, o in L.items() if o['count']}      # leaves out the two shell scripts that the suite never runs
clean = {t: o for t, o in L.items() if o['trees'] and not any(k.startswith('SNT:') for k in o['count'])}


def mandatory(body):
    """Production names outside [ ] and { } in every alternative (brackets of the language count as optional)."""
    alts, cur, depth = [], set(), 0
    for tok in re.findall(r'[A-Za-z_$][\w$]*|[\[\]{}|]', body):
        if tok in '[{':
            depth += 1
        elif tok in ']}':
            depth = max(0, depth - 1)
        elif tok == '|' and depth == 0:
            alts.append(cur); cur = set()
        elif tok in prods and depth == 0:
            cur.add(tok)
    alts.append(cur)
    return set.intersection(*alts)


NOTSO = {   # text matches that a check of the source ruled out
    'pulse_control_specparam': "PATHPULSE$ = 0 without the parentheses of the production is an ordinary specparam",
    'remain_active_flag': 'the sixth argument of $fullskew is event_based_flag; no test gives a seventh',
    'assignment_pattern_variable_lvalue': "only '{x:a, y:b} = s, which is not the production's form (a syntax error)",
    'module_path_operator': 'not a production: see bytext2.py'}
ELSEWHERE = {   # production: test, source line and text; HLC gives no message on that line
    'incomplete_class_scoped_type': ('ErrorCatalog/chapter-6/6--error_rules', 161, 'typedef r20_c::T r20_ct;'),
    'type_identifier_or_class_type': ('ErrorCatalog/chapter-6/6--error_rules', 161, 'typedef r20_c::T r20_ct;'),
    'set_covergroup_expression': ('ErrorCatalog/chapter-19/19--error_rules', 106, 'bins s[] = r696_a;'),
    'module_path_mintypmax_expression': ('TestMacros/TestMacros', 238, 'if (!S0 && !(S10 || S11) && CLR) ... in xl.v')}
# On the same line of xl.v; other tests without a syntax error use these two, but no C++ program among them.
ALSO = {p: {'TestMacros/TestMacros'} for p in ('unary_module_path_operator', 'binary_module_path_operator')}
TEXT = collections.defaultdict(dict)
for f in sorted(HERE.glob('bytext*.[0-9]*.json')):
    for p, v in json.load(open(f)).items():
        for t, m in v:
            if p not in NOTSO and not any(k.startswith('SNT:') for k in L[t]['count']):
                TEXT[p][t] = m
MAPS = ['Google/chapter-33/file_in_two_libraries', 'Google/chapter-33/illegal_config', 'LibraryIntercon/LibraryIntercon', 'UnitLibrary/UnitLibrary']
for p in ('library_text', 'library_description', 'library_declaration', 'library_identifier'):
    TEXT[p].update({t: 'library map file' for t in MAPS})
TEXT['include_statement']['UnitLibrary/UnitLibrary'] = 'include lib_1.map;'
for p in ('let_list_of_arguments', 'let_actual_arg'):
    TEXT[p].update({t: m for t, m in TEXT['let_expression'].items() if re.search(r'\w\s*\([^)]*\w', m.split('...')[-1])})
kind_tests, edge_tests = collections.defaultdict(set), collections.defaultdict(set)
for t, o in clean.items():
    for k in o['kinds']:
        kind_tests[k.lower()].add(t)
        kind_tests['=' + k].add(t)
    for e in o['edges']:
        edge_tests[e].add(t)
edge_tests['$fatal>INTEGRAL_NUMBER'] = {t for t in json.load(open(HERE / 'finish_number.json')) if t in clean}
exec(open(HERE / 'renamed.py', encoding='utf-8').read())
how, tests = {}, collections.defaultdict(set)
for p in prods:
    s = set(kind_tests.get(p, ()))
    for alt in RENAMED.get(p, []):
        s |= edge_tests[alt] if '>' in alt else kind_tests.get('=' + alt, set())
    if s:
        how[p], tests[p] = 'node' if p in kind_tests else 'renamed', s
how['white_space'], tests['white_space'] = 'text', set(clean)            # every source has blanks
for p in prods:
    if TEXT.get(p):
        how.setdefault(p, 'text')
        tests[p] |= set(TEXT[p])
must = {p: mandatory(prods[p]['body']) - {p} for p in prods}
changed = True
while changed:
    changed = False
    for p in list(how):
        for q in must[p]:
            if not tests[p] <= tests[q]:
                tests[q] |= tests[p]
                how.setdefault(q, 'implied by ' + p)
                changed = True
for p, (t, line, text) in ELSEWHERE.items():
    if p not in how:
        assert not [m for m in L[t]['msgs'] if m[3] == line and m[0] != 'WRN'], (p, t)
        how[p], tests[p] = 'elsewhere', {t}
        TEXT[p] = {t: text}
G = json.load(open(HERE.parent / 'gtest/gtest.json'))
cpp = {r['test'] for r in G.values()}
heading = {}
out = {'tests': len(clean), 'tests_with_tree': sum(1 for o in L.values() if o['trees']), 'elsewhere': ELSEWHERE, 'prods': {}, 'subs': {}, 'notso': NOTSO}
for p in prods:
    ts = tests[p] if p in how else set()
    out['prods'][p] = {'sub': prods[p]['sub'], 'how': how.get(p), 'tests': len(ts), 'cpp': len((ts | ALSO.get(p, set())) & cpp),
                       'chapter': sum(1 for t in ts & cpp if re.match(r'Google/chapter-\d+/', t)), 'ex': sorted(ts, key=lambda t: (t not in cpp, not t.startswith('Google/chapter'), sum(L[t]['kinds'].values()) if isinstance(L[t]['kinds'], dict) else len(L[t]['kinds'])))[:3],
                       'text': next(iter(TEXT.get(p, {}).items()), None)}
for s in heads:
    ps = [p for p in prods if prods[p]['sub'] == s]
    # z_or_x stands in A.7.5.3 but is mostly the x or z of a literal such as 'x (A.8.4): it does not count a test for A.7.5.3.
    ts = set().union(*[tests[p] for p in ps if p in how and p != 'z_or_x']) if ps else set()
    out['subs'][s] = {'title': heads[s], 'prods': len(ps), 'used': sum(p in how for p in ps), 'left': [p for p in ps if p not in how],
                      'cpp_used': sum(1 for p in ps if p in how and (tests[p] | ALSO.get(p, set())) & cpp),
                      'only_regression': [p for p in ps if p in how and not (tests[p] | ALSO.get(p, set())) & cpp],
                      'tests': len(ts), 'cpp': len(ts & cpp), 'chapter': sum(1 for t in ts & cpp if re.match(r'Google/chapter-\d+/', t))}
json.dump(out, open(HERE / 'annex_a.json', 'w'), indent=1)
if __name__ == '__main__':
    print(len(clean), 'tests;', len(prods), 'productions; used', len(how), collections.Counter(h.split()[0] for h in how.values()),
          '; in a C++ program', sum(1 for p in how if out['prods'][p]['cpp']), '; left', len(prods) - len(how))
    for s, r in out['subs'].items():
        print(s, r['title'], '|', r['used'], '/', r['prods'], '| C++', r['cpp_used'], '| tests', r['tests'], 'cpp', r['cpp'], 'chapter', r['chapter'], '|', ' '.join(r['left']), '| regression only:', ' '.join(r['only_regression']))
