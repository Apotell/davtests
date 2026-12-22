import json, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-26/"
RUN = E + "runs/20261218-194237/"
cases = json.load(open(RUN + "cases.json", encoding="utf-8"))
bycase = collections.defaultdict(list)
for c in cases:
    bycase[c["program"]].append(c)
sk = {}
order = []
for line in open(RUN + "skeleton.md", encoding="utf-8"):
    m = re.match(r"\| (\S+) · ([^|]*?) \| \? \| \? \| (.*) \| \? \|$", line.rstrip("\n"))
    if m:
        order.append(m.group(1)); sk[m.group(1)] = (m.group(2), m.group(3))

def esc(s): return s.replace("_", "\\_")
def desc(name):
    for l in open(E + "inventory/" + name + ".txt", encoding="utf-8"):
        m = re.match(r"\s*\d+\| :description: (.*)", l)
        if m:
            d = m.group(1).strip()
            d = re.sub(r"'([^']+)'", lambda m: "`%s`" % m.group(1), d)
            parts = re.split(r"(`[^`]*`)", d)
            parts = [p if p.startswith("`") else re.sub(r"\b(\w+_\w+(?:_\w+)*)\b", lambda m: "`%s`" % m.group(1), p) for p in parts]
            return "".join(parts)
    return "?"
def tnames(name):
    out = []
    for l in open(E + "inventory/" + name + ".txt", encoding="utf-8"):
        m = re.match(r"  T (\w+):", l)
        if m: out.append(m.group(1))
    return out

# per program: (against/differently, issues, tags {case: id})
D = json.load(open(E + "state/s2_judge.json", encoding="utf-8"))
rows = []
for n in order:
    st, msg = sk[n]
    j = D.get(n, {})
    cs = {c["test"].split(".")[-1]: c for c in bycase.get(n, [])}
    names = [c["test"].split(".")[-1] for c in bycase.get(n, [])] or tnames(n)
    tags = j.get("tags", {})
    ok = [x for x in names if cs.get(x, {}).get("status") == "PASS"]
    bad = [x for x in names if cs.get(x, {}).get("status") in ("FAIL",)]
    skp = [x for x in names if cs.get(x, {}).get("status") == "SKIPPED"]
    parts = ["Fixture: " + desc(n)]
    if j.get("extra"): parts.append(j["extra"])
    if ok:
        s = ", ".join(ok[:8]) + (" and %d more" % (len(ok) - 8) if len(ok) > 8 else "")
        parts.append("Passing cases: " + s)
    if bad: parts.append("Failing cases (HLC reports no error for the fixture): " + ", ".join(bad) + " (" + j.get("failid", "?") + ")")
    if skp: parts.append("Skipped: " + ", ".join(skp) + " (" + j.get("failid", "?") + ")")
    if not cs: parts.append("Not run, the program does not build; its source asserts: " + ", ".join(names))
    asserts = " • ".join(parts)
    iss = j.get("issues", [])
    issues = " ".join("• " + i for i in iss) if iss else "none"
    if "initial" in msg and "expecting {" in msg:
        msg = "`[SNT:PA5508] 26:2: Syntax error: extraneous input 'initial' expecting {';', 'interface', 'program', 'virtual', 'class', 'endpackage', 'timeunit', [token list cut]}`"
    rows.append("| %s · %s | %s | %s | %s | %s |" % (esc(n), st, asserts, j.get("against", "none"), msg, issues))
head = open(E + "state/s2_head.md", encoding="utf-8").read()
open(E + "state/s2.md", "w", encoding="utf-8", newline="\n").write(head + "\n".join(rows) + "\n")
print(len(rows), "rows")
