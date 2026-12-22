import json, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-18/"
RUN = E + "runs/20261217-235139/"
cases = json.load(open(RUN + "cases.json", encoding="utf-8"))
progs = {p["name"]: p for p in json.load(open(E + "programs.json", encoding="utf-8"))}
fmsgs = json.load(open(E + "fixture_msgs.json", encoding="utf-8"))
order = []
for line in open(RUN + "skeleton.md", encoding="utf-8"):
    m = re.match(r"\| (\S+) · ", line)
    if m and m.group(1) != "Program":
        order.append(m.group(1))
bycase = collections.defaultdict(list)
for c in cases:
    bycase[c["program"]].append(c)

KEY = re.compile(r"\b(rand|randc|constraint|dist|inside|solve|unique|foreach|soft|randomize|rand_mode|"
                 r"constraint_mode|randsequence|randcase|srandom|get_randstate|set_randstate|urandom|"
                 r"urandom_range|pre_randomize|post_randomize|extern|pure|sum|repeat|join|break|return|"
                 r"local|std)\b|->|\$urandom")

def fixture(name):
    lines, opts, inside = [], "", False
    for l in open(E + "inventory/" + name + ".txt", encoding="utf-8"):
        if l.startswith("HLC:"):
            opts = l
        if l.startswith("SV "):
            inside = True
            continue
        if l.startswith("HDR:"):
            break
        if inside:
            m = re.match(r"\s*(\d+)\| (.*)", l.rstrip("\n"))
            if m:
                lines.append((int(m.group(1)), m.group(2)))
    return lines, opts

def key_lines(lines):
    out, past_hdr = [], False
    for n, t in lines:
        if "*/" in t:
            past_hdr = True
            continue
        if not past_hdr:
            continue
        s = t.strip()
        if not s or s.startswith("//") or "`" in s or "|" in s or "uvm_" in s or "phase" in s:
            continue
        if s.startswith(("class ", "endclass", "module", "endmodule", "import ")):
            continue
        if KEY.search(s) and len(s) <= 90:
            out.append((n, s))
    return out

def oldnum(name):
    m = re.match(r"(18(?:\.\d+)+)--", name)
    return m.group(1) if m else None

UVM_MSG = ("The 148 UVM-library errors and warnings common to every UVM program (OBS-1): 102 `[ERR:CP5857]` "
           "(BUG-19) and 46 others")
LOCKIN = re.compile(r"Should\w*But")
tests, obs = {}, {}
def tref(key):
    if key not in tests:
        tests[key] = "TEST-%d" % (len(tests) + 1)
    return tests[key]

rows = []
tot_cases = tot_skip = 0
for name in order:
    cs = bycase[name]
    npass = sum(c["status"] == "PASS" for c in cs)
    nskip = sum(c["status"] == "SKIPPED" for c in cs)
    tot_cases += len(cs); tot_skip += nskip
    lines, opts = fixture(name)
    uvm = "uvm_pkg" in opts
    clause = progs[name]["clause"]
    head = "%s · %d/%d%s" % (name.replace("_", "\\_"), npass, len(cs), ", %d skipped" % nskip if nskip else "")
    # column 2
    kl = key_lines(lines)[:3]
    fx = "; ".join("line %d `%s`" % (n, s) for n, s in kl) if kl else "no randomization construct outside the UVM scaffolding"
    passed = [c["test"] for c in cs if c["status"] == "PASS"]
    scaff = [t for t in passed if re.match(r"(Env|Top|ModuleTop|ClassEnv|SourceFile|FileUses|FileDeclares|UvmPkg|RunPhase(Has|Body|Raises|Drops)|Initial(Constructs|Calls)|ThenBranchIsUvm|ElseBranchIsUvm|NoError|Compiler|NoFatal)", t)]
    shown = [t for t in passed if t not in scaff]
    more = len(shown) - 8
    col2 = "Fixture: %s • Cases: %s" % (fx, ", ".join(shown[:8]) if shown else "none")
    if more > 0:
        col2 += " and %d more on the same declarations" % more
    if scaff:
        lay = any(re.match(r"(SourceFile|FileUses|FileDeclares|UvmPkg)", t) for t in scaff)
        what = ("the UVM scaffolding (env class, run\\_phase, module top)" if uvm else "") 
        what += (", " if uvm else "") + ("the file layout and the error count" if lay else "the error count")
        col2 += " • %d %s on %s" % (len(scaff), "case" if len(scaff) == 1 else "cases", what)
    # column 3 and known issues
    against, issues = [], []
    on = oldnum(name)
    if name == "18.9--controlling-constraints-with-constraint_mode_1":
        against.append("Its `:tags:` line says 18.8; constraint\\_mode() is 18.9 (%s)" % tref("num"))
        issues.append(tref("num"))
    elif on and on != clause:
        against.append("Named after IEEE 1800-2017 %s; the 2023 clause is %s (%s)" % (on, clause, tref("num")))
        issues.append(tref("num"))
    lk = [t for t in passed if LOCKIN.search(t)]
    if lk:
        against.append("%s: the name says HLC fails, but the case asserts the LRM model and passes (%s)"
                       % (", ".join(lk), tref("lockin")))
        issues.append(tref("lockin"))
    if any(re.match(r"RangeShouldBe0To4", t) for t in lk):
        against.append("RangeShouldBe0To4ButIsNot asserts the size form of `int B[5]` (no left range, a "
                       "one-operand subtract of 5 as right range), while 18.14--random-stability\\_1 expects "
                       "the bounds 0 and 4 (%s)" % tref("range"))
        issues.append(tref("range")); issues.append("OBS-2")
    for c in cs:
        if c["status"] != "SKIPPED":
            continue
        msg = c["msg"].split("\n", 1)[1].strip() if "\n" in c["msg"] else c["msg"].strip()
        if msg.startswith("HLC report a number of binding issues with UVM"):
            against.append("%s is skipped unconditionally: “%s” (%s)" % (c["test"], msg, tref("uvmskip")))
            issues.append(tref("uvmskip"))
        elif msg.startswith("Design is not elaborated"):
            against.append("%s skipped: “%s”; a run-time value needs a simulator" % (c["test"], msg))
        elif "pure" in msg:
            against.append("%s skipped: “%s” (BUG-5)" % (c["test"], msg))
            issues.append("BUG-5")
        elif "rand_mode" in msg:
            against.append("%s skipped: “%s” IEEE 1800-2023 declares this form `function void object[.random_variable].rand_mode(bit on_off);`, so a MethodFuncCall is right; the task form is IEEE 1800-2017 (%s)" % (c["test"], msg, tref("taskform")))
            issues.append(tref("taskform"))
        elif "tab1[5]" in msg:
            against.append("%s skipped: “%s” The definition model keeps `[5]` as a size, as for `[2]` in "
                           "chapter 7; the bounds 0 and 4 are elaboration facts (OBS-2, interpretation; %s)"
                           % (c["test"], msg, tref("range")))
            issues.append("OBS-2"); issues.append(tref("range"))
        else:
            against.append("%s skipped: “%s”" % (c["test"], msg))
    if name == "18.9--controlling-constraints-with-constraint_mode_0":
        against.append("ConstraintModeStatementIsTaskFormOnObjC1 rightly expects a MethodFuncCall for `obj.c1.constraint_mode(0);` (line 37), but its name and message call it the task form, the IEEE 1800-2017 term; 2023 declares `function void object[.constraint_identifier].constraint_mode(bit on_off);` (%s)" % tref("taskform"))
        issues.append(tref("taskform"))
    if name in ("18.12--randomization-of-scope-variables_0", "18.12.1--adding-constraints-to-scope-variables_0"):
        against.append("The `.hlc` file passes `-nobuiltin`, which removes the std package, so "
                       "`std::randomize` on line 19 is unbound; no case checks the call (%s)" % tref("nobuiltin"))
        issues.append(tref("nobuiltin"))
    col3 = " • ".join(against) if against else "none"
    # column 4
    fm = fmsgs.get(name, [])
    fm = [m.rstrip(",") for m in fm]
    parts = ["`%s`" % m for m in fm]
    if uvm:
        parts.append(UVM_MSG + ("" if fm else "; none from the fixture lines"))
        issues = ["OBS-1", "BUG-19"] + issues
    col4 = " • ".join(parts) if parts else "none"
    seen = []
    for i in issues:
        if i not in seen:
            seen.append(i)
    col5 = " ".join("• " + i for i in seen) if seen else "none"
    rows.append("| %s | %s | %s | %s | %s |" % (head, col2, col3, col4, col5))

json.dump(tests, open(E + "state/test_ids.json", "w"), indent=1)
print(len(rows), tot_cases, tot_skip, tests, file=sys.stderr)
with open(E + "state/s2_rows.md", "w", encoding="utf-8") as f:
    f.write("\n".join(rows) + "\n")
