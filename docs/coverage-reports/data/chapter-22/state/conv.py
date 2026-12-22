import re, sys
# {{text}} -> code span (double backticks when the text holds a backtick)
def code(s):
    import re as _r
    runs = [len(x) for x in _r.findall(r"`+", s)]
    if not runs: return "`" + s + "`"
    f = "`" * (max(runs) + 1)
    return f + " " + s + " " + f
for f in sys.argv[1:]:
    s = open(f, encoding="utf-8").read()
    out = re.sub(r"\{\{(.*?)\}\}", lambda m: code(m.group(1)), s)
    SP = re.compile(r"(?<!`)(`+)(?!`).+?(?<!`)\1(?!`)")
    parts, pos, res = [], 0, []
    for m in SP.finditer(out):
        res.append(re.sub(r"(?<!\\)_", r"\\_", out[pos:m.start()])); res.append(m.group(0)); pos = m.end()
    res.append(re.sub(r"(?<!\\)_", r"\\_", out[pos:]))
    out = "".join(res)
    rest = SP.sub("", out)
    if "`" in rest:
        for i, l in enumerate(rest.split("\n")):
            if "`" in l:
                print(f, "stray backtick, line", i + 1, l[:100])
    open(f.replace(".src", ".md"), "w", encoding="utf-8", newline="\n").write(out)
    print(f, "->", f.replace(".src", ".md"))
