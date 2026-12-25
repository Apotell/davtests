#!/usr/bin/env python3
"""update_events.py - bring the HLC messages quoted in the reports up to date with a new event table.

The reports quote HLC's messages as HLC printed them ("[ERR:CP5894] 23:25: Illegal member type in r.").
When HLC renumbers or rewords its events, the quotes go stale. docs/coverage/events_baseline.json
records the event table the reports are written against; this script compares it with the event
table of the regression run in input/ (events.json of the Summary artifact) and rewrites every
report.yaml:

  - each tag [SEV:XXNNNN] gets the event's new severity and code;
  - the message after the tag is re-rendered from the new wording when it still matches the old one
    (the values in it are kept); when it does not match, only the tag changes and the place is listed;
  - a bare code (CP5894) and an old event name (CompFailedToBind) in the text get the new ones.

An event is followed from the old table to the new one by its name; a name that lost its category
prefix (CompFailedToBind -> FailedToBind) is found too, and ALIASES lists the other renames. Events
with no match are listed and left as they are.

Then events_baseline.json becomes the new table (unless --dry-run), so the next run starts from it.

  python update_events.py [--new input/summary/events.json] [--old events_baseline.json] [-c N ...] [--dry-run]
"""
import argparse, json, re, sys
from pathlib import Path

try:
    from ruamel.yaml import YAML
    from ruamel.yaml.scalarstring import ScalarString
except ImportError:
    sys.exit('needs ruamel.yaml: pip install -r docs/coverage/requirements.txt')

ROOT = Path(__file__).resolve().parent.parent
CHAPTERS = ROOT / 'chapters'
BASELINE = ROOT / 'events_baseline.json'
INPUT_EVENTS = ROOT / 'input' / 'summary' / 'events.json'

SEVERITY_TAG = {'Error': 'ERR', 'Warning': 'WRN', 'Syntax': 'SNT', 'Fatal': 'FTL', 'Note': 'NTE', 'Info': 'INF'}
CATEGORY_PREFIX = re.compile(r'^(Cmd|Pp|Pa|Comp|Pyth|Elab|Lib|Lint|User|Dev)(?=[A-Z])')
# Old name -> new name, for renames that are more than a dropped category prefix.
ALIASES = {
    'PpUnkownMacro': 'UnknownMacro',
    'PpUndefUnkownMacro': 'UndefUnknownMacro',
    'PaSyntaxError': 'ParseError',  # the parser's own syntax error; SyntaxError is the preprocessor's
}
TAG = re.compile(r'\[([A-Z]{3}):([A-Z]{2}\d{4})\]')


class Table:
    def __init__(self, data):
        pre = {c['name']: c.get('prefix', '') for c in data.get('categories', [])}
        self.events = []
        for e in data.get('events', []):
            e = dict(e)
            e['tag'] = '%s%04d' % (pre.get(e.get('category'), '??'), e['code'])
            self.events.append(e)
        self.by_tag = {e['tag']: e for e in self.events}
        self.by_name = {e['name']: e for e in self.events}

    def dump(self):
        cats = {}
        for e in self.events:
            cats.setdefault(e.get('category'), e['tag'][:2])
        return {'categories': [{'name': k, 'prefix': v} for k, v in sorted(cats.items(), key=lambda x: str(x[0]))],
                'events': [{k: e[k] for k in ('code', 'name', 'category', 'severity', 'params', 'message') if k in e}
                           for e in sorted(self.events, key=lambda x: x['code'])]}


def follow(old_event, new):
    nm = old_event['name']
    for cand in (ALIASES.get(nm), nm, CATEGORY_PREFIX.sub('', nm)):
        if cand and cand in new.by_name:
            return new.by_name[cand]
    return None


def template_regex(line):
    """A regex for one rendered message line, with a named group per placeholder."""
    out, names, pos = [], [], 0
    for m in re.finditer(r'\{\{|\}\}|\{(\w+)\}', line):
        out.append(re.escape(line[pos:m.start()]))
        if m.group(1):
            g = m.group(1)
            if g in names:
                out.append('(?P=%s)' % g)
            else:
                names.append(g)
                out.append('(?P<%s>.+?)' % g)
        else:
            out.append(re.escape(m.group(0)[0]))
        pos = m.end()
    out.append(re.escape(line[pos:]))
    return ''.join(out), names


def render(line, values):
    return re.sub(r'\{\{|\}\}|\{(\w+)\}', lambda m: values.get(m.group(1), '') if m.group(1) else m.group(0)[0], line)


class Updater:
    def __init__(self, old, new):
        self.old, self.new = old, new
        self.map = {}          # old tag -> new event
        self.unmapped = set()
        for e in old.events:
            n = follow(e, new)
            if n is not None:
                self.map[e['tag']] = n
        self.names = {e['name']: self.map[e['tag']]['name'] for e in old.events
                      if e['tag'] in self.map and self.map[e['tag']]['name'] != e['name']}
        self.not_rerendered = []

    def message(self, old_e, new_e, rest):
        """rest is the text after a tag: an optional position, then the message. Returns it rewritten."""
        m = re.match(r'(\s*(?:(?:[^\s:]+:)?\d+(?::\d+)?:?\s+)?)', rest)
        lead = m.group(1) if m else ''
        body = rest[len(lead):]
        old_line = (old_e.get('message') or [''])[0]
        new_line = (new_e.get('message') or [''])[0]
        if old_line == new_line or not old_line:
            return rest, True
        rx, names = template_regex(old_line)
        mm = re.match(rx + r'(?=[.,;)]|\s|$)', body)
        if not mm:
            return rest, False
        values = mm.groupdict()
        _, new_names = template_regex(new_line)
        if set(new_names) - set(values):
            # renamed parameters: take the values in order
            ordered = [values[n] for n in names]
            values = dict(zip(new_names, ordered))
        return lead + render(new_line, values) + body[mm.end():], True

    def text(self, s, where):
        changed = False

        def tag(m):
            nonlocal changed
            old_e = self.old.by_tag.get(m.group(2))
            new_e = self.map.get(m.group(2))
            if old_e is None or new_e is None:
                if old_e is not None:
                    self.unmapped.add(m.group(2))
                return m.group(0)
            changed = True
            return '[%s:%s]' % (SEVERITY_TAG.get(new_e.get('severity'), m.group(1)), new_e['tag'])

        out, pos = [], 0
        for m in TAG.finditer(s):
            out.append(s[pos:m.start()])
            new_tag = tag(m)
            out.append(new_tag)
            pos = m.end()
            old_e, new_e = self.old.by_tag.get(m.group(2)), self.map.get(m.group(2))
            if old_e is not None and new_e is not None:
                nxt = TAG.search(s, pos)
                end = nxt.start() if nxt else len(s)
                seg, ok = self.message(old_e, new_e, s[pos:end])
                if not ok:
                    self.not_rerendered.append('%s: %s%s' % (where, new_tag, s[pos:end][:70]))
                out.append(seg)
                pos = end
        out.append(s[pos:])
        s2 = ''.join(out)

        def bare(m):
            new_e = self.map.get(m.group(0))
            return new_e['tag'] if new_e else m.group(0)
        s2 = re.sub(r'(?<![\[:A-Za-z0-9])(?:CM|PP|PA|CP|PY|EL|LB|LN|US|DV|DE|DL)\d{4}\b', bare, s2)
        if self.names:
            s2 = re.sub(r'\b(%s)\b' % '|'.join(sorted(map(re.escape, self.names), key=len, reverse=True)),
                        lambda m: self.names[m.group(1)], s2)
        return s2


def lcpos(node, how, key, default):
    try:
        return getattr(node.lc, how)(key)
    except (AttributeError, KeyError, IndexError, TypeError):
        return default


def walk(node, fn, where='', out=None, pos=None):
    """Applies fn to every string; returns [(line, column, style, old, new)] for the changed ones."""
    out = [] if out is None else out
    if isinstance(node, dict):
        for k in list(node.keys()):
            p = lcpos(node, 'value', k, pos)
            node[k] = walk(node[k], fn, '%s.%s' % (where, k), out, p)[0]
    elif isinstance(node, list):
        for i in range(len(node)):
            p = lcpos(node, 'item', i, pos)
            node[i] = walk(node[i], fn, '%s[%d]' % (where, i), out, p)[0]
    elif isinstance(node, str):
        t = fn(str(node), where)
        if t != str(node):
            out.append((pos, getattr(node, 'style', None), str(node), t))
            return (type(node)(t) if isinstance(node, ScalarString) else t), out
    return node, out


def encode(s, style):
    if style == '"':
        s = s.replace('\\', '\\\\').replace('"', '\\"')
        return ''.join(c if ord(c) < 128 else '\\u%04x' % ord(c) for c in s)
    if style == "'":
        return s.replace("'", "''")
    return s


def chunks(old, new):
    """The changed stretches of a string, as (old text, new text), each widened to whole words."""
    from difflib import SequenceMatcher
    a, b = re.findall(r'\s+|\S+', old), re.findall(r'\s+|\S+', new)
    ops = [op for op in SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if op[0] != 'equal']
    groups = []
    for op in ops:
        if groups and op[1] - groups[-1][2] <= 2:
            groups[-1] = (groups[-1][0], groups[-1][1], op[2], groups[-1][3], op[4])
        else:
            groups.append(op)
    res = []
    for _, i1, i2, j1, j2 in groups:
        if i1 == i2:  # pure insertion: anchor it on the word before
            k = i1 - 1
            while k >= 0 and a[k].isspace():
                k -= 1
            i1, j1 = k, j1 - (i2 - k)
        res.append((''.join(a[i1:i2]), ''.join(b[j1:j2])))
    return res


def patch(text, changes):
    """Edits the changed scalars in place in the file text, so that the layout is kept and only the
    changed words show in the diff. Returns None when a change cannot be placed."""
    starts = [0]
    for line in text.splitlines(keepends=True):
        starts.append(starts[-1] + len(line))
    edits, done = [], 0
    for pos, style, old, new in changes:   # in document order
        if pos is None:
            patch.why = 'no position for %r' % old[:60]
            return None
        at = max(starts[pos[0]] + pos[1], done)
        for o, n in chunks(old, new):
            # whitespace both sides keep is left alone (it may be a line fold in the file)
            while o[:1].isspace() and o[:1] == n[:1]:
                o, n = o[1:], n[1:]
            while o[-1:].isspace() and o[-1:] == n[-1:]:
                o, n = o[:-1], n[:-1]
            words = [encode(w, style) for w in o.split()]
            if not words:
                patch.why = 'empty change in %r' % old[:60]
                return None
            # whole words only: a change never starts or ends inside a word
            rx = r'''(?<![^\s'"{\[\\])''' + (r'(?:\s+|\\\n\s*\\ )' if style == '"' else r'\s+').join(map(re.escape, words)) + r'''(?![^\s'",}\]\\])'''
            rx = (r'\s+' if o[:1].isspace() else '') + rx + (r'\s+' if o[-1:].isspace() else '')
            m = re.compile(rx).search(text, at)
            if m is None:
                patch.why = 'not found after line %d: %r' % (text.count('\n', 0, at) + 1, o[:60])
                return None
            edits.append((m.start(), m.end(), encode(n, style)))
            at = done = m.end()
    for s, e, r in sorted(edits, reverse=True):
        text = text[:s] + r + text[e:]
    return text


def same(a, b):
    if isinstance(a, dict):
        return isinstance(b, dict) and list(a) == list(b) and all(same(a[k], b[k]) for k in a)
    if isinstance(a, list):
        return isinstance(b, list) and len(a) == len(b) and all(map(same, a, b))
    return a == b


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--old', default=str(BASELINE), help='event table the reports are written against')
    ap.add_argument('--new', default=str(INPUT_EVENTS), help='event table to bring them to')
    ap.add_argument('-c', '--chapter', type=int, nargs='*')
    ap.add_argument('--dry-run', action='store_true')
    a = ap.parse_args()
    old = Table(json.load(open(a.old, encoding='utf-8')))
    new = Table(json.load(open(a.new, encoding='utf-8')))
    up = Updater(old, new)
    changed_files = 0
    for d in sorted(CHAPTERS.glob('chapter-*'), key=lambda p: int(p.name.split('-')[1])):
        n = int(d.name.split('-')[1])
        if a.chapter and n not in a.chapter:
            continue
        f = d / 'report.yaml'
        if not f.exists():
            continue
        raw = f.read_bytes().decode('utf-8')
        eol = '\r\n' if '\r\n' in raw else '\n'
        text = raw.replace('\r\n', '\n')
        yaml = YAML()
        yaml.preserve_quotes = True
        data, changes = walk(yaml.load(text), lambda s, w: up.text(s, 'chapter %d%s' % (n, w)))
        if not changes:
            continue
        out = patch(text, changes)
        patch.why = 'the edited file reads back differently'
        if out is None or not same(data, YAML().load(out)):
            # could not edit in place: write the whole file back (the layout may change)
            print('REWRITTEN   chapter %d: the changes could not be made in place (%s)' % (n, patch.why))
            from io import StringIO
            buf = StringIO()
            yaml.width = 4096
            yaml.dump(data, buf)
            out = buf.getvalue()
        changed_files += 1
        if not a.dry_run:
            f.write_bytes(out.replace('\n', eol).encode('utf-8'))
    print('%d report(s) %s' % (changed_files, 'would change' if a.dry_run else 'updated'))
    for t in sorted(up.unmapped):
        print('NOT MAPPED  %s %s: no event of that name in the new table (left as is)' % (t, old.by_tag[t]['name']))
    for x in up.not_rerendered:
        print('TAG ONLY    %s' % x)
    if not a.dry_run and Path(a.new).resolve() != Path(a.old).resolve():
        BASELINE.write_text(json.dumps(new.dump(), indent=1) + '\n', encoding='utf-8')
        print('events_baseline.json now holds the new table (%d events)' % len(new.events))
    return up


if __name__ == '__main__':
    main()
