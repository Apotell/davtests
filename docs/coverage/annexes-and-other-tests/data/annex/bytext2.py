"""Second text search: Annex A productions that HLC's tree does not tell apart and that need more than one regular
expression (names collected first, arguments counted, conditions of module paths taken apart).

Usage: python bytext2.py <part> <parts>  -> bytext2.<part>.json: production -> [test, matched text]
"""
import gzip, json, re, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
V2 = HERE.parent
from bytext import CMT, ID
KW = set(open(HERE.parents[3] / 'scripts/reserved_keywords.txt').read().split())


def args(t, i):
    """Top-level arguments of the parenthesis that opens at t[i]."""
    out, cur, d = [], '', 0
    for c in t[i:i + 4000]:
        if c in '([{':
            d += 1
            if d == 1:
                continue
        elif c in ')]}':
            d -= 1
            if d == 0:
                return out + [cur.strip()]
        if c == ',' and d == 1:
            out.append(cur.strip()); cur = ''
        else:
            cur += c
    return []


def paren(t, i):
    d = 0
    for j in range(i, min(len(t), i + 3000)):
        d += (t[j] == '(') - (t[j] == ')')
        if d == 0:
            return t[i + 1:j], j + 1
    return '', i + 1


def scan(t):
    o = {}

    def put(p, m):
        o.setdefault(p, re.sub(r'\s+', ' ', m)[:200])
    if 'covergroup' in t:
        for n in set(re.findall(r'\bcovergroup\s+(?!extends\b)(%s)' % ID, t)):
            m = re.search(r'(?<![\w.$])%s\s+%s\s*(?:\[[^\]]*\]\s*)?(?:=\s*new\b|;|,)' % (re.escape(n), ID), t)
            if m:
                put('ps_covergroup_identifier', m.group(0))
        for m in re.finditer(r'\b(?:illegal_|ignore_)?bins\s+%s\s*(?:\[[^\]]*\])?\s*=\s*([^;]*);' % ID, t):
            e = m.group(1).strip()
            if re.match(r'\(', e) and re.search(r'\[\s*(\*|=|->)', e) and 'binsof' not in e:
                put('repeat_range', m.group(0))
            if re.search(r'\bwith\b', e):
                put('with_covergroup_expression', m.group(0))
            if re.search(r'\bmatches\b', e):
                put('integer_covergroup_expression', m.group(0))
            if re.match(r"(?!default\b|binsof\b)%s(?:\s*::\s*%s|\s*\.\s*%s|\s*\[[^\]]*\]|\s*\([^;]*\))*\s*(?:iff\b.*)?$" % (ID, ID, ID), e):
                before = t[:m.start()]
                cross = before.rfind('cross') > before.rfind('coverpoint')
                put('cross_set_expression' if cross else 'set_covergroup_expression', m.group(0))
    for m in re.finditer(r'\$(?:setuphold|recrem)\s*\(', t):
        a = args(t, m.end() - 1)
        for i, p in ((5, 'timestamp_condition'), (6, 'timecheck_condition'), (7, 'delayed_reference'), (8, 'delayed_data')):
            if len(a) > i and a[i]:
                put(p, m.group(0) + ', '.join(a) + ')')
    m = re.search(r'\bedge\s*\[[^\]]*\]', t)
    if m:
        put('edge_control_specifier', m.group(0))
    if '&&&' in t and 'specify' in t:
        for m in re.finditer(r"&&&\s*\(?\s*[^,;]*?(?:===?|!==?)\s*(1'[bB][01]|'[bB][01]|[01])\s*[,)]", t):
            put('scalar_constant', m.group(0))
    if 'specify' in t:
        for sp in re.findall(r'\bspecify\b(.*?)\bendspecify\b', t, re.S):
            for m in re.finditer(r'\bif\s*\(', sp):
                c, j = paren(sp, m.end() - 1)
                r = re.match(r'\s*\(([^;]*?)[*=]>', sp[j:])
                if not r:
                    continue
                full = 'if (' + c + ') (' + r.group(1) + ' ..'
                if re.search(r'(?:^|[(,?:]|[&|^=]\s)\s*(?:!(?!=)|~|&(?!&)|\|(?!\|)|\^)\s*[\w({]', c):
                    put('unary_module_path_operator', full)
                if re.search(r'[\w)\]}]\s*(?:==|!=|&&|\|\||&|\||\^~|~\^|\^)\s*[\w({!~&|^]', c):
                    put('binary_module_path_operator', full)
                if '?' in c:
                    put('module_path_conditional_expression', full)
                if re.search(r'(?<!\w)\(', c):
                    put('module_path_mintypmax_expression', full)
                if '{' in c:
                    put('module_path_concatenation', full)
                    if re.search(r'\{\s*[\w\']+\s*\{', c):
                        put('module_path_multiple_concatenation', full)
        m = re.search(r'\bPATHPULSE\$[\w$]*\s*=\s*\(([^()]*)\)', t)
        if m:
            put('reject_limit_value', m.group(0))
        for m in re.finditer(r'\bPATHPULSE\$[\w$]*\s*=\s*\(([^()]*,[^()]*)\)', t):
            put('error_limit_value', m.group(0))
    for m in re.finditer(r'\blet\s+(%s)\s*(?:\(|=)' % ID, t):
        n = re.escape(m.group(1))
        u = re.search(r'\b(?:parameter|localparam)\b[^;]*=[^;]*(?<![\w$.])%s\s*\([^;]*;' % n, t) or \
            re.search(r'\[[^\]:;]*(?<![\w$.])%s\s*\([^\];]*:[^\];]*\]' % n, t)
        if u:
            put('constant_let_expression', u.group(0))
    for k, p in (('property', 'hierarchical_property_identifier'), ('sequence', 'hierarchical_sequence_identifier')):
        if re.search(r'\b%s\b' % k, t):
            for n in set(re.findall(r'(?<!assert )(?<!assume )(?<!cover )\b%s\s+(%s)\s*[;(]' % (k, ID), t)) - KW:
                for m in re.finditer(r'\b(?:assert|assume|cover|restrict)\s+(?:property|sequence)\s*\(((?:[^()]|\((?:[^()]|\([^()]*\))*\))*)\)', t):
                    u = re.search(r'\b%s\s*\.\s*%s\b(?!\s*\.)' % (ID, re.escape(n)), m.group(1))
                    if u:
                        put(p, m.group(0))
    if 'disable' in t:
        for n in set(re.findall(r'\btask\s+(?:automatic\s+|static\s+)?(%s)' % ID, t)) - KW:
            m = re.search(r'\bdisable\s+(?:%s\s*\.\s*)*%s\s*;' % (ID, re.escape(n)), t)
            if m:
                put('hierarchical_task_identifier', m.group(0))
    m = re.search(r'\b(?:int|logic|bit|byte|reg|integer|string|real|%s)\s+(?:\[[^\]]*\]\s*)*%s\s*\[\s*\]\s*(?:\[[^\]]*\]\s*)*(?:=\s*new\s*\[[^;]*)?;' % (ID, ID), t)
    if m:
        put('dynamic_array_variable_identifier', m.group(0))
    for n in set(re.findall(r'\btype\s+(%s)\s*(?=[=,)])' % ID, t)) - KW:
        m = re.search(r'\btypedef\s+%s\s*::\s*%s(?:\s*::\s*%s)*\s+%s\s*;' % (n, ID, ID, ID), t) or \
            re.search(r'\btype\s+%s\s*=\s*%s\s*::\s*%s' % (ID, n, ID), t)
        if m:
            put('incomplete_class_scoped_type', m.group(0))
    return o


if __name__ == '__main__':
    part, parts = int(sys.argv[1]), int(sys.argv[2])
    tests = [l.strip() for l in open(V2 / 'tests_new.txt', encoding='utf-8') if l.strip()]
    size = {t: f.stat().st_size for t in tests for f in [V2 / 'golden/pp' / (t.replace('/', '__') + '.gz')] if f.exists()}
    out = {}
    for t in sorted(size, key=size.get)[part::parts]:
        txt = gzip.open(V2 / 'golden/pp' / (t.replace('/', '__') + '.gz'), 'rt', encoding='utf-8', errors='surrogateescape').read()
        for p, m in scan(CMT.sub(' ', txt)).items():
            out.setdefault(p, []).append([t, m])
    json.dump(out, open(HERE / ('bytext2.%d.json' % part), 'w'))
    print(part, {p: len(v) for p, v in out.items()})
