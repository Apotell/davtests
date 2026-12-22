import json, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-22/"
RUN = E + "runs/20261218-183338/"
cases = json.load(open(RUN + "cases.json", encoding="utf-8"))
sk = {}
order = []
for line in open(RUN + "skeleton.md", encoding="utf-8"):
    m = re.match(r"\| (\S+) \S (\d+)/(\d+)(?:, (\d+) skipped)? \| \? \| \? \| (.*) \| \? \|$", line.rstrip("\n"))
    if m:
        order.append(m.group(1)); sk[m.group(1)] = (int(m.group(2)), int(m.group(3)), m.group(4), m.group(5))
bycase = collections.defaultdict(list)
for c in cases:
    bycase[c["program"]].append(c)
def code(s):
    runs = [len(x) for x in re.findall(r"`+", s)]
    if not runs: return "`" + s + "`"
    f = "`" * (max(runs) + 1)
    return f + " " + s + " " + f
def cvt(s):
    return re.sub(r"\[\[(.*?)\]\]", lambda m: code(m.group(1)), s)
def esc(s): return s.replace("_", "\\_")
def short(msg):
    def f(m):
        body = m.group(1)
        if len(body) > 120:
            return "expecting {" + ", ".join(body.split(", ")[:3]) + ", ...}"
        return m.group(0)
    return re.sub(r"expecting \{(.*)\}", f, msg)
def fixture(name):
    lines, inside = [], False
    for l in open(E + "inventory/" + name + ".txt", encoding="utf-8"):
        if l.startswith("SV "): inside = True; continue
        if l.startswith("HDR:"): break
        if inside:
            m = re.match(r"\s*(\d+)\| (.*)", l.rstrip("\n"))
            if m: lines.append((int(m.group(1)), m.group(2)))
    return lines
def key_lines(lines):
    out, past = [], False
    for n, t in lines:
        if "*/" in t and not past: past = True; continue
        if not past: continue
        s = t.strip()
        if not s or s.startswith("//") or "|" in s or s in ("endmodule", "end", "endmodule;"): continue
        if s.startswith("module ") or s.startswith("module\t"): continue
        out.append((n, s))
    return out
BP = re.compile(r"^(ModuleTop|DesignHasExactlyOneModuleTop|CompilerReportsZeroErrors|CompilesWithoutErrors|CompilesWithNoErrors|TopIsTheOnlyTopLevelInstance|SourceFileRecordedOnce|SourceFileHasNo|SourceFileHasOne|SourceFileRecordsOne|NoDesignObjectsDeclared|NoOtherDesignObjectsDeclared|TopModule|TopHasOneNullPort|NothingElseIsDeclared|ErrorsOnlyOn|ErrorsStayOn|NoErrorsOn|NoCascade|DesignHasNoDesignElements|DesignHasNoModules|CompilationUnitIsEmpty|NoTopLevel|PreprocessesAndParses)")
AG = json.load(open(E + "state/judge.json", encoding="utf-8"))
rows = []
for p in order:
    ok, tot, sks, msgs = sk[p]
    cs = bycase[p]
    names = [c["test"] for c in cs]
    st0 = {c["test"]: c["status"] for c in cs}
    bp = [n for n in names if BP.match(n) and st0[n] == "PASS"]
    st = {c["test"]: c["status"] for c in cs}
    rest = [n for n in names if not BP.match(n) and st[n] == "PASS" and n not in AG.get(p, {}).get("x", [])]
    kl = key_lines(fixture(p))
    fx = " ".join("line %d %s" % (n, code(s[:70])) for n, s in kl[:3])
    if len(kl) > 3: fx += " and %d more fixture lines" % (len(kl) - 3)
    cl = ", ".join(rest[:8]) + (" and %d more" % (len(rest) - 8) if len(rest) > 8 else "")
    cell1 = "Fixture: %s" % fx
    if rest: cell1 += " \u2022 Cases: " + esc(cl)
    if bp: cell1 += " \u2022 %d cases on the module, the source file and the error count" % len(bp)
    j = AG.get(p, {})
    if j.get("a"): cell1 += " \u2022 " + cvt(j["a"])
    cell2 = cvt(j.get("b", "none"))
    msgtxt = " \u2022 ".join(code(short(x)[1:-1]) for x in msgs.split(" \u2022 ")) if msgs != "none" else "none"
    ki = j.get("k", "none")
    prog = esc(p)
    cnt = "%d/%d" % (ok, tot) + (", %d skipped" % int(sks) if sks else "")
    rows.append("| %s \u00b7 %s | %s | %s | %s | %s |" % (prog, cnt, cell1, cell2, msgtxt, ki))
hdr = open(E + "state/s2_head.md", encoding="utf-8").read()
open(E + "state/s2.md", "w", encoding="utf-8").write(hdr + "\n| Program \u00b7 cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |\n|---|---|---|---|---|\n" + "\n".join(rows) + "\n")
print(len(rows), "rows")
