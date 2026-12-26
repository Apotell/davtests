"""Uses of grammar productions that HLC's tree does not name, found by text in the preprocessed sources of every
test (comments and strings removed; golden/pp). Writes annex/bytext.json: production -> tests and first matches.

Usage: python bytext.py <part> <parts>   (then grammar.py merges the parts)
"""
import gzip, json, re, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
V2 = HERE.parent
CMT = re.compile(r'//[^\n]*|/\*.*?\*/|"""(?:\\.|.)*?"""|"(?:\\.|[^"\\\n])*"', re.S)
ID = r'[A-Za-z_][\w$]*'
RX = {
    'ref_declaration': r'(?:;|\)|\bmodule\s+\w+\s*\([^()]*\)\s*;)\s*ref\s+(?:\w+\s+)+%s\s*(?:,\s*%s\s*)*;' % (ID, ID),
    'bind_target_instance_list': r'\bbind\s+%s\s*:\s*[\w.\[\]]+' % ID,
    'pulse_control_specparam': r'\bPATHPULSE\$',
    'dpi_task_import_property': r'\bimport\s+(?:context\s+)task\b|\bimport\s+context\s+(?:\w+\s*=\s*)?task\b',
    'c_identifier': r'\b(?:import|export)\s+(?:context\s+|pure\s+)?%s\s*=\s*(?:function|task)\b' % ID,
    'dynamic_override_specifiers': r'\b(?:function|task|virtual|class|constraint)\s*:\s*(?:initial|extends|final)\b',
    'modport_clocking_declaration': r'\bmodport\b[^;]*?\bclocking\s+%s' % ID,
    'property_lvar_port_direction': r'\bproperty\s+%s\s*\([^;]*?\blocal\s+input\b' % ID,
    'sequence_lvar_port_direction': r'\bsequence\s+%s\s*\([^;]*?\blocal\s+(?:input|inout|output)\b' % ID,
    'property_case_item': r'\bproperty\s+%s(?:(?!\bendproperty\b).)*?\bcase\s*\(' % ID,
    'block_event_expression': r'@@\s*\(',
    'repeat_range': r'\bbins\s+%s(?:\s*\[[^\]]*\])?\s*=\s*\([^;{}]*\[\s*(?:\*|=|->)' % ID,
    'with_covergroup_expression': r'\bbins\s+%s(?:\s*\[[^\]]*\])?\s*=\s*(?:\{[^;]*\}|%s)\s*with\s*\(' % (ID, ID),
    'let_expression': None,
    'assignment_pattern_net_lvalue': r"\bassign\s*(?:#\S+\s*)?'\{[^;=]*\}\s*=(?!=)",
    'assignment_pattern_variable_lvalue': r"(?:;|\bbegin|\balways_comb|\)|\binitial)\s*'\{[^;=]*\}\s*<?=(?!=)",
    'clocking_drive': None,
    'triple_quoted_string': None,
    'edge_control_specifier': r'\bedge\s*\[\s*[01xXzZ]{2}',
    'ps_covergroup_identifier': r'\bcovergroup\s+extends\b',
    'delayed_data': r'\$(?:setuphold|recrem)\s*\((?:[^;,]*,){7,8}\s*%s' % ID,
    'remain_active_flag': r'\$(?:timeskew|fullskew)\s*\((?:[^;,]*,){5,6}[^;,)]+',
    'incomplete_class_scoped_type': r'\btypedef\s+%s\s*::\s*%s\s*::' % (ID, ID),
    'hierarchical_block_identifier': r'\bdisable\s+(?!fork\b)%s(?:\s*\.\s*%s)*\s*;' % (ID, ID),
    'module_path_conditional_expression': r'\bif\s*\([^;()]*\?[^;()]*\)\s*\(\s*(?:posedge|negedge)?\s*[\w\[\]:, ]+[*=]>',
    'module_path_operator': r'\bif\s*\(([^;]*?)\)\s*\(\s*(?:posedge|negedge)?\s*[\w\[\]:, ]+(?:[+-]\s*)?[*=]>',
}
RAW = {'triple_quoted_string': r'"""'}


def let_used(t):
    for m in re.finditer(r'\blet\s+(%s)\s*(?:\(|=)' % ID, t):
        u = re.search(r'(?<![\w$.])%s\b\s*(\()?' % re.escape(m.group(1)), t[m.end():])
        if u:
            return t[m.start():m.start() + 60] + ' ... ' + t[m.end() + u.start():m.end() + u.start() + 50]
    return None


def cb_drive(t):
    for m in re.finditer(r'\bclocking\s+(%s)\s*@' % ID, t):
        u = re.search(r'\b%s\s*\.\s*%s(?:\s*\[[^\]]*\])?\s*<=[^;]*;' % (re.escape(m.group(1)), ID), t)
        if u:
            return u.group(0)
    return None


if __name__ == '__main__':
    part, parts = int(sys.argv[1]), int(sys.argv[2])
    tests = [l.strip() for l in open(V2 / 'tests_new.txt', encoding='utf-8') if l.strip()]
    out = {}
    for t in tests[part::parts]:
        f = V2 / 'golden/pp' / (t.replace('/', '__') + '.gz')
        if not f.exists():
            continue
        raw = gzip.open(f, 'rt', encoding='utf-8', errors='surrogateescape').read()
        txt = CMT.sub(' ', raw)
        for p, rx in RX.items():
            hit = None
            if p == 'let_expression':
                hit = let_used(txt)
            elif p == 'clocking_drive':
                hit = cb_drive(txt)
            elif p in RAW:
                m = re.search(RAW[p], re.sub(r'//[^\n]*|/\*.*?\*/', ' ', raw, flags=re.S))
                hit = raw[max(0, m.start() - 30):m.end() + 40] if m else None
            else:
                m = re.search(rx, txt, re.S)
                hit = m.group(0) if m else None
            if hit:
                out.setdefault(p, []).append([t, re.sub(r'\s+', ' ', hit)[:200]])
    json.dump(out, open(HERE / ('bytext.%d.json' % part), 'w'))
    print(part, {p: len(v) for p, v in out.items()})
