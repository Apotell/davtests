"""Reads the syntax trees HLC prints (-d ast): node kinds, parent>child pairs and literal forms, with their counts."""
import re
LINE = re.compile(rb'^(?:(AST_DEBUG_BEGIN|AST_DEBUG_END)|FILE<\d+>:(\S+)|( *)n<(.*?)> u<\d+> t<(\w+)>.*)\r?$', re.M)
TOKENS = re.compile(rb'INTEGRAL_NUMBER|REAL_NUMBER|QUOTED_STRING|LINE_COMMENT|BLOCK_COMMENT|(?:ONE_)?TICK_\w+')


def forms(kind, text):
    """Literal forms that the token kinds do not tell apart, as pseudo kinds "#name"."""
    t, out = text.decode('utf-8', 'replace').strip(), set()
    if kind == b'INTEGRAL_NUMBER':
        m = re.match(r"^(\d[\d_]*)?\s*'\s*([sS]?)([bBoOdDhH])\s*([0-9a-fA-FxXzZ?_]+)$", t)
        if m:
            base = m.group(3).lower()
            out.add({'b': '#bin', 'o': '#oct', 'd': '#dec_base', 'h': '#hex'}[base])
            out |= {'#sized'} if m.group(1) else set()
            out |= {'#signed_base'} if m.group(2) else set()
            out |= {'#x'} if re.search('[xX]', m.group(4)) else set()
            out |= {'#z'} if re.search('[zZ?]', m.group(4)) else set()
        elif re.match(r'^\d[\d_]*$', t):
            out.add('#dec')
        else:
            out.add('#other_number')
    elif kind == b'REAL_NUMBER':
        out |= {'#exp'} if re.search('[eE]', t) else {'#fixed'}
        out |= {'#exp_sign'} if re.search('[eE][+-]', t) else set()
    elif kind == b'QUOTED_STRING':
        out |= {'#triple'} if t.startswith('"""') else set()
        out |= {'#escape'} if '\\' in t else set()
    elif kind.endswith(b'COMMENT'):
        out |= {'#comment_text'} if len(t) > 2 else set()
    elif kind.startswith(b'TICK_'):                        # '0 '1 'x 'z
        out.add('#unbased')
        out |= {'#unbased_zx'} if kind[-1:].lower() in (b'x', b'z') else set()
    return out


class Trees:
    """Feed it the text of a log, in one piece or in the parts HLC split it into (in order)."""

    def __init__(self):
        self.kinds, self.edges, self.trees = {}, {}, 0
        self.on, self.stack, self.seen = False, [], set()

    def feed(self, data):
        for m in LINE.finditer(data):
            mark, file, ind, txt, k = m.groups()
            if mark:
                self.on = mark == b'AST_DEBUG_BEGIN'
                self.trees += self.on
                self.stack, self.seen = [], set()
            elif file is not None:
                if self.on and file.startswith(b'$Scratch/builtin'):      # HLC's own built-in source
                    self.on = False
                    self.trees -= 1
            elif self.on:
                d = len(ind) // 2
                del self.stack[d:]
                self.kinds[k] = self.kinds.get(k, 0) + 1
                if self.stack:
                    e = (self.stack[-1], k)
                    self.edges[e] = self.edges.get(e, 0) + 1
                self.stack.append(k)
                if TOKENS.fullmatch(k) and (k, txt) not in self.seen:
                    self.seen.add((k, txt))
                    for f in forms(k, txt):
                        self.kinds[f.encode()] = self.kinds.get(f.encode(), 0) + 1

    def result(self):
        return {'trees': self.trees, 'kinds': {k.decode(): v for k, v in self.kinds.items()},
                'edges': {a.decode() + '>' + b.decode(): v for (a, b), v in self.edges.items()}}
