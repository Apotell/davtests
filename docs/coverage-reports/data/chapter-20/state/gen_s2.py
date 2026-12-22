import json, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-20/"
RUN = E + "runs/20261218-091157/"
cases = json.load(open(RUN + "cases.json", encoding="utf-8"))
order = []
for line in open(RUN + "skeleton.md", encoding="utf-8"):
    m = re.match(r"\| (\S+) \S ", line)
    if m and m.group(1) != "Program":
        order.append(m.group(1))
bycase = collections.defaultdict(list)
for c in cases:
    bycase[c["program"]].append(c)


def esc(s):
    return s.replace("_", "\\_")


def fixture(name):
    lines, inside = [], False
    for l in open(E + "inventory/" + name + ".txt", encoding="utf-8"):
        if l.startswith("SV "):
            inside = True
            continue
        if l.startswith("HDR:"):
            break
        if inside:
            m = re.match(r"\s*(\d+)\| (.*)", l.rstrip("\n"))
            if m:
                lines.append((int(m.group(1)), m.group(2)))
    return lines


def key_lines(lines):
    out, past = [], False
    for n, t in lines:
        if "*/" in t:
            past = True
            continue
        if not past:
            continue
        s = t.strip()
        if "|" in s or "`" in s or not s:
            continue
        names = re.findall(r"\$[a-z_0-9$]+", s)
        if [x for x in names if x != "$display"] or s.startswith("`timescale"):
            out.append((n, s))
    return out


def msgs(name):
    out = []
    for l in open(RUN + "run/test_" + name + ".log", encoding="utf-8", errors="replace"):
        if re.match(r"\[(ERR|WRN|SNT|FAT):", l):
            m = re.sub(r"\$Source0\d/[^:]*:", "", l.strip())
            if m not in out:
                out.append(m)
    return out


SCAFF = re.compile(r"^(ModuleExists|ModuleHasOneInitialProcess|InitialBody\w*|InitialStmtIsDisplaySysTaskCall|"
                   r"StmtIsDisplaySysTaskCall|DisplayCallHas\w*|DisplayCallsHaveExpectedFormats|"
                   r"Stmt1IsDisplayWithFormatAndLogAnd)$")
TESTS = {
    "num4": "TEST-1", "isunb": "TEST-2", "bnf7": "TEST-3", "num15": "TEST-4",
}
rows = []
tot = 0
for name in order:
    cs = bycase[name]
    npass = sum(c["status"] == "PASS" for c in cs)
    tot += len(cs)
    head = "%s · %d/%d" % (esc(name), npass, len(cs))
    kl = key_lines(fixture(name))[:3]
    fx = "; ".join("line %d `%s`" % (n, s) for n, s in kl)
    passed = [c["test"] for c in cs if c["status"] == "PASS"]
    scaff = [t for t in passed if SCAFF.match(t)]
    errc = [t for t in passed if t == "CompilesWithNoErrors"]
    shown = [t for t in passed if t not in scaff and t not in errc]
    col2 = "Fixture: %s • Cases: %s" % (fx, ", ".join(esc(t) for t in shown[:8]))
    if len(shown) > 8:
        col2 += " and %d more on the same calls" % (len(shown) - 8)
    if scaff:
        disp = any("Display" in t for t in scaff)
        col2 += " • %d %s on the module%s" % (len(scaff), "case" if len(scaff) == 1 else "cases",
                                                ", its initial block and the `$display` around the call" if disp
                                                else " and its initial block")
    if errc:
        col2 += " • 1 case on the error count"
    against, issues = [], []
    if name in ("20.4--printtimescale", "20.4--printtimescale-hier"):
        against.append("The header cites `Sec 20.4.1, \"$printtimescale\"`; in IEEE 1800-2023 "
                       "`$printtimescale` is 20.4.2, and 20.4.1 is the timescale retrieval functions (%s)"
                       % TESTS["num4"])
        issues.append(TESTS["num4"])
    if name == "20.4--printtimescale-hier":
        against.append("TopAndMod0AreTopLevelButMod1IsNot checks the top-level modules (23.3.1) only when "
                       "the model is elaborated; in this run it checked that no module is top-level, so its "
                       "elaborated half is UNVERIFIED")
    if name == "20.4--timeformat":
        against.append("The header cites `Sec 20.4.2, \"$timeformat\"`; in IEEE 1800-2023 `$timeformat` "
                       "is 20.4.3 (%s)" % TESTS["num4"])
        issues.append(TESTS["num4"])
    if name == "20.6--isunbounded":
        against.append("FirstIsUnboundedArgumentIsLiteral1 holds `$isunbounded(1)` (line 21) as a legal "
                       "call, and the header quotes the syntax as `$isunbounded ( constant_expression )`; "
                       "IEEE 1800-2023 20.6.3 says “The argument shall be a parameter name.” No case "
                       "expects an error for line 21, and HLC gives none (BUG-10, %s)" % TESTS["isunb"])
        issues += ["BUG-10", TESTS["isunb"]]
    if name.startswith("20.7--"):
        against.append("The header quotes the production as `array_dimension_function ( array_identifier "
                       "[ , dimension_expression ] )`; the IEEE 1800-2023 text has `array_expression` there, "
                       "and a second form with a data\\_type (%s)" % TESTS["bnf7"])
        issues.append(TESTS["bnf7"])
    if name.startswith("20.15--"):
        new = "20.14.1" if name == "20.15--random" else "20.14.2"
        if name == "20.15--random":
            cite = "`Sec 20.15.2, \"$random function\"`"
        else:
            cite = ("“Sec 20.15, \"Probabilistic distribution functions\"” and quotes a declaration "
                    "`function integer %s (inout integer seed, ...)` that is not in the IEEE 1800-2023 text"
                    % re.search(r"\$dist_\w+", " ".join(s for _, s in kl)).group(0))
        against.append("Named and tagged 20.15, and the header cites %s; in IEEE 1800-2023 this is %s, "
                       "and 20.15 is the stochastic analysis tasks (%s)" % (cite, new, TESTS["num15"]))
        issues.append(TESTS["num15"])
    col3 = " • ".join(against) if against else "none"
    ms = msgs(name)
    col4 = " • ".join("`%s`" % m for m in ms) if ms else "none"
    if any("CP5887" in m for m in ms):
        issues = ["OBS-1"] + issues
    col5 = " ".join("• " + i for i in dict.fromkeys(issues)) if issues else "none"
    rows.append("| %s | %s | %s | %s | %s |" % (head, col2, col3, col4, col5))

print(len(rows), tot, file=sys.stderr)
with open(E + "state/s2_rows.md", "w", encoding="utf-8") as f:
    f.write("\n".join(rows) + "\n")
