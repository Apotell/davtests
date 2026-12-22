import json, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-25/"
S = E + "state/"
RUN = E + "runs/20261218-183134/"
cases = json.load(open(RUN + "cases.json", encoding="utf-8"))
progs = {p["name"]: p["clause"] for p in json.load(open(E + "programs.json", encoding="utf-8"))}
def esc(n): return n.replace("_", "\\_")
# ---------- counts of section 1
c1 = collections.Counter()
outside = 0
for l in open(S + "s1_rows.md", encoding="utf-8"):
    cells = [c.strip() for c in l.strip().strip("|").split(" | ")]
    if "outside clause 25" in cells[0]:
        outside += 1; continue
    c1[cells[-1]] += 1
R1 = sum(c1.values())
print("s1", c1, R1, outside, file=sys.stderr)
# ---------- section 5
cnt = collections.defaultdict(lambda: [set(), 0, 0, 0, 0])
for c in cases:
    k = cnt[progs[c["program"]]]
    k[0].add(c["program"]); k[1] += 1
    k[2] += c["status"] == "PASS"; k[3] += c["status"] == "SKIPPED"; k[4] += c["status"] == "FAIL"
def tests(cl):
    ps = sorted(cnt[cl][0]) if cl in cnt else []
    if not ps: return "none"
    if len(ps) <= 5: return ", ".join(esc(p) for p in ps)
    pref = {"25.3": "25.3-", "25.3.2": "25.3.2--", "25.3.3": "25.3.3--", "25.4": "25.4--", "25.5": "25.5--", "25.5.4": "25.5.4--",
            "25.6": "25.6--", "25.7.2": "25.7.2--", "25.7.3": "25.7.3--", "25.7.4": "25.7.4--", "25.8": "25.8--", "25.9": "25.9--"}.get(cl)
    if cl == "25.9": return "11 programs `25.9--*` and illegal\\_virtual\\_interface"
    if cl == "25.10": return "8 programs `25.10--*`"
    return "%d programs `%s*`" % (len(ps), pref)
def res(cl):
    p, n, ok, sk, fl = cnt[cl]
    s = "%d %s, %d %s: %d PASS" % (len(p), "program" if len(p) == 1 else "programs", n, "case" if n == 1 else "cases", ok)
    if sk: s += ", %d SKIPPED" % sk
    if fl: s += ", %d FAIL" % fl
    return s + "."
rows5 = [
("25.1", "General", None, "Informative", "None", "Not applicable"),
("25.2", "Overview", None, "Informative", "None", "Not applicable"),
("25.3", "Interface syntax", "x", "Declaration forms, items, illegal declarations and instantiations are modelled or reported. Repro r01: a connection through a generate block is not reported. Repros r03 and r04: the rules 1 and 3 are met", "BUG-1 (BUG-12, BUG-14 and BUG-18 are found here but break 7.4.2, 23.5 and 37.49)", "Partially supported"),
("25.3.1", "Example without using interfaces", None, "Informative", "None", "Not applicable"),
("25.3.2", "Interface example using a named bundle", "x", "Named interface ports, all connection forms, member access and the two illegal connections are right", "None", "Supported"),
("25.3.3", "Interface example using a generic bundle", "x", "Generic ports, the two illegal declarations and the implicit-port rule are right; DV8514 warnings on members reached through a generic port (OBS-4). BUG-12 is found here but breaks 7.4.2", "None", "Supported"),
("25.4", "Ports in interfaces", "x", "Port styles, connections, hierarchical access and the illegal ports are right. BUG-13 is found here but breaks 23.2.2.2", "None", "Supported"),
("25.5", "Modports", "x", "Declarations, selection in the header and at the instance, the name rules and the access restriction in the header are right. The restriction through a generic port or an instance-chosen modport is UNVERIFIED (r22, r26). The failing case is BUG-10, a 25.10 rule", "None; BUG-10 is found here but breaks 25.10, and BUG-12 and BUG-17 break 7.4.2 and 37.30", "Supported"),
("25.5.1", "Example of named port bundle", "x", "Modports selected in the module header are right", "None", "Supported"),
("25.5.2", "Example of connecting port bundle", "x", "A modport selected in the module instance is right", "None", "Supported"),
("25.5.3", "Example of connecting port bundle to generic interface", "x", "A modport given to a generic port is held; DV8514 warnings on the members (OBS-4)", "None", "Supported"),
("25.5.4", "Modport expressions", "x", "Named ports, empty expressions, the duplicate-name rule and the illegal expressions are right", "None", "Supported"),
("25.5.5", "Clocking blocks and modports", "x", "Clocking blocks listed in a modport are held; a clocking block of another interface is reported", "None", "Supported"),
("25.6", "Interfaces and specify blocks", "x", "Modport signals as terminals and the ref terminal rule are right. BUG-16 is found here but breaks 30.3", "None; BUG-16 is found here but breaks 30.3", "Supported"),
("25.7", "Tasks and functions in interfaces", "x", "Definition, import, prototypes and the import prototype match are right. Repros r08, r09, r11, r16: calls through a generic port are errors, a hierarchical task definition without extern or export, an extern forkjoin prototype mismatch and a parameter-sized prototype mismatch are not reported. The elaboration errors are UNVERIFIED (r10)", "BUG-2, BUG-3, BUG-4, BUG-5", "Partially supported"),
("25.7.1", "Example of using tasks in interface", "x", "Calls through a named port are right and an undefined task is reported. The call through a generic port is an error on a legal line", "BUG-2", "Partially supported"),
("25.7.2", "Example of using tasks in modports", "x", "Import by name and by prototype and the restriction in the module header are right. The restriction with the modport chosen at the instance is UNVERIFIED (r26)", "None", "Supported"),
("25.7.3", "Example of exporting tasks and functions", "x", "Export by a module and the call from another module are right. One case fails to compile calls through a generic port (BUG-2). A hierarchical task definition without extern or export is not reported (BUG-3). Export mismatches are UNVERIFIED (r10)", "BUG-2, BUG-3", "Partially supported"),
("25.7.4", "Example of multiple task exports", "x", "Calls of extern forkjoin tasks and the function-forkjoin syntax error are right. Repros r11, r12, r13: a prototype mismatch is not reported and the legal disable statements get DL2516 errors. Multiple export is UNVERIFIED (r14)", "BUG-4, BUG-6", "Partially supported"),
("25.8", "Parameterized interfaces", "x", "Parameters, overrides, port header and call errors are right. Repro r16: a parameter-sized prototype mismatch is not reported. BUG-11 and BUG-15 are found here but break 6.20.4 and 23.10.2.2", "BUG-5", "Partially supported"),
("25.9", "Virtual interfaces", "x", "Declaration, assignment, comparison, the port, item and union rules and the parameter and modport compatibility are right. Repros r17, r18, r19: a continuous assignment from a virtual interface, a relational operator and a virtual interface of an interface with a hierarchical reference are not reported. BUG-12 is found here but breaks 7.4.2", "BUG-7, BUG-8, BUG-9", "Partially supported"),
("25.9.1", "Virtual interfaces and clocking blocks", "x", "A clocking block driven through a virtual interface is right", "None", "Supported"),
("25.9.2", "Virtual interface modports and clocking blocks", "x", "A clocking block outside the modport is reported. BUG-17 is found here but breaks 37.30", "None; BUG-17 is found here but breaks 37.30", "Supported"),
("25.10", "Access to interface objects", "x", "Hierarchical access and the modport restriction through a named port are right. Repro r07: the typedef and the localparam through a generic modport port are an error. An unresolved hierarchical name is UNVERIFIED (r21)", "BUG-10", "Partially supported"),
]
cnt5 = collections.Counter(r[5] for r in rows5)
print("s5", cnt5, len(rows5), file=sys.stderr)
out = []
for cl, feat, t, result, bug, st in rows5:
    if t is None: tt, rr = "none", result
    else: tt, rr = tests(cl), res(cl) + " " + result
    out.append("| %s | %s | %s | %s | %s | %s |" % (cl, feat, tt, rr, bug, st))
n5 = len(rows5)
sup, par, nsu, nte, nap = cnt5["Supported"], cnt5["Partially supported"], cnt5["Not supported"], cnt5["Not tested"], cnt5["Not applicable"]
intro5 = ("Of the %d subclauses of clause 25, %d are Supported, %d are Partially supported (25.3, 25.7, 25.7.1, 25.7.3, 25.7.4, 25.8, 25.9 and 25.10), %d are Not supported, %d are Not tested and %d are Not applicable. "
 "Supported means every aspect that a test checked is right and no bug of the subclause affects it; Partially supported means a bug affects part of it and another part works (shown by a test or by a repro control); "
 "Not supported means HLC gets every checked aspect wrong; Not tested means no test checks it; Not applicable means informative text. "
 "Test(s) lists the programs counted under the subclause in section 3, with a glob and its count when there are more than 5, and the counts under Result are the cases counted under the subclause. "
 "A bug of another clause found by a test of the subclause is named under Bug ID as \"found here but breaks X.Y\" and leaves the status unchanged. "
 "Four subclauses (25.5, 25.7.2 and none other) hold a result that is UNVERIFIED in section 1 for one aspect, named under Result; their status describes the aspects that were checked.") % (n5, sup, par, nsu, nte, nap)
intro5 = intro5.replace("Four subclauses (25.5, 25.7.2 and none other) hold a result that is UNVERIFIED in section 1 for one aspect, named under Result; their status describes the aspects that were checked.",
 "In 25.5 and 25.7.2 one aspect is UNVERIFIED in section 1 (named under Result); the status describes the aspects that were checked.")
open(S + "s5.md", "w", encoding="utf-8").write("## 5. Chapter summary table\n\n" + intro5 + "\n\n| Clause | Feature | Test(s) | Result | Bug ID | Customer-facing status |\n|---|---|---|---|---|---|\n" + "\n".join(out) + "\n")
# ---------- section 1 file
intro1 = ("One row per requirement of clause 25, taken from the IEEE 1800-2023 text (pages 780-806); the coverage sheet was used only for topic names. **Asserted by** lists at most 5 test programs; **AGAINST THE STANDARD** would mark a program whose cases expect the opposite of the requirement, and there is none. **HLC reports** is what the run log, the model dump or a repro shows. Status: Supported, Partially supported, Not supported, Not tested, Not applicable, UNVERIFIED. "
 "Run-time behaviour (values, run-time errors) is out of scope and marked Not tested. A requirement that needs the elaborated model is UNVERIFIED, because the elaborating option is unknown (section 7). "
 "Where the text says \"an elaboration error\", or the check needs the instances of a generic port or of a modport chosen at the instance, the row is UNVERIFIED. "
 "The last %d rows are rules of other clauses that chapter 25 tests assert; they are not counted among the %d requirements of clause 25. ") % (outside, R1)
rows = open(S + "s1_rows.md", encoding="utf-8").read()
open(S + "s1.md", "w", encoding="utf-8").write("## 1. LRM requirements: asserted or not\n\n" + intro1 + "\n\n| Clause | Requirement | Asserted by | HLC reports | Status |\n|---|---|---|---|---|\n" + rows)
# ---------- section 2
s2rows = open(S + "s2_rows.md", encoding="utf-8").read()
npr, ncs = len({c["program"] for c in cases}), len(cases)
intro2 = ("One row per test program, in clause order: %d programs, %d cases, 55 skipped. **Asserts, in line with the LRM** gives the fixture's description in the program's own words and names the passing cases (the first 7, with a count of the rest), then the skipped and failing cases; the expectations of the passing cases follow the standard, and no case of this chapter asserts a behaviour that the standard forbids. "
 "**Asserts against or differently from the LRM** names a skip that should be gated on the elaborated model (TEST-1), a header that is out of date (TEST-2) and a case that compares an internal message identifier (OBS-7); \"none\" means nothing to report. "
 "**HLC messages in the run log** quotes every error, warning and note HLC printed in the 2026-12-18 run for the fixture, with the `$Source0N/<fixture>.sv` path cut to line:column; \"none\" means 0 errors and 0 warnings, and a long expected-token list of a syntax error is cut at `{token list cut}`. "
 "The top-module notes are left out, and so is `[WRN:PA5506] No timescale set` for illegal\\_virtual\\_interface, the only program whose `.hlc` file passes no `-timescale`. "
 "**Known issues** points to section 4: BUG = HLC defect, TEST = test defect, OBS = observation. Cases are passed/total.") % (npr, ncs)
open(S + "s2.md", "w", encoding="utf-8").write("## 2. Test inventory\n\n" + intro2 + "\n\n| Program \u00b7 cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |\n|---|---|---|---|---|\n" + s2rows)
# ---------- section 3
res_md = open(RUN + "results.md", encoding="utf-8").read().split("## Cases not passing")[0].strip().splitlines()
tab = []
for l in res_md:
    if l.startswith("| Clause"):
        tab.append("| Clause | Programs | Cases | PASS | FAIL | SKIPPED |"); tab.append("|---|---|---|---|---|---|")
    elif l.startswith("|---"): continue
    elif l.startswith("|"):
        c = [x.strip() for x in l.strip("|").split("|")]
        tab.append("| %s |" % " | ".join(c[:6]))
sk = open(S + "s3_skips.md", encoding="utf-8").read()
s3 = """## 3. Build and run

All 176 programs built with 0 errors (ninja, 176 targets), and each test executable exited with code 0. Of the 725 cases, 668 PASS, 2 FAIL and 55 SKIPPED; BUILD ERROR and CRASH are 0 in every row. Programs are counted under their IEEE 1800-2023 subclause as named; `illegal_virtual_interface` has no number in its name and is counted under 25.9, the subclause of its fixture (section 7).

""" + "\n".join(tab) + """

No passing case locks in a bug that this report found; the 2 failing cases and the 35 skipped cases that wait for a fix are the cases that meet the bugs. Section 2 names every program with HLC's messages.

### Failed tests

| Program | Test | Message (verbatim) |
|---|---|---|
| 25.5--mp\\_unused\\_and\\_attributes | MpUnusedAndAttributesTest.CompilesWithoutErrors | `Expected equality of these values: stats.m_errors Which is: 1 0` (cpp line 327) |
| 25.10--if\\_typedef\\_localparam\\_via\\_port | IfTypedefLocalparamViaPortTest.CompilesWithoutErrors | `Expected equality of these values: m_session->getEventListener()->getStats().m_errors Which is: 1 0` (cpp line 110) |

Both failures are HLC bugs (BUG-10), not test defects: the fixture is legal and HLC prints `[ERR:DL2510] 53:11: Unknown or undefined type "i::choice".` (25.5--mp\\_unused\\_and\\_attributes) and `[ERR:DL2510] 31:11: Unknown or undefined type "i::choice".` (25.10--if\\_typedef\\_localparam\\_via\\_port) for `typedef i.choice yes_no;` through the generic port `interface.mp i`. Repro r07 shows the same error with a module control that uses the named port and gets no message.

### Skipped tests

All 55 skips are `GTEST_SKIP()` calls that run unconditionally. None needs a simulator.

""" + sk
open(S + "s3.md", "w", encoding="utf-8").write(s3)
# ---------- verdict
verdict = ("**Verdict (Windows only).** HLC 1.84 against the chapter 25 suite at `bd6dd7023`: all 176 programs build. Of 725 cases, **668 PASS, 2 FAIL, 55 SKIPPED, 0 BUILD ERROR, 0 CRASH**. "
 "The 2 failures are one HLC bug (BUG-10: an error on a legal typedef through a generic modport port). Of the 55 skips, 35 wait for an HLC fix, 19 are checks that need the elaborated model and are skipped without a gate (TEST-1), and 1 compares a message identifier (OBS-7). "
 "The pass rate overstates conformance: **18 HLC bugs** (section 4) are shown by repros, 8 of them for rules of other clauses that chapter 25 tests assert. No passing case locks in a bug; every bug has a skipped or failing case and a repro (29 repros in all, section 4). "
 "Of the %d requirements of clause 25 (section 1), %d are supported, %d partially supported, %d not supported, %d not tested and %d UNVERIFIED; %d are informative. "
 "%d more rows cover rules of other clauses that chapter 25 tests assert: 1 partially supported and 7 not supported (BUG-11 to BUG-18). "
 "By subclause (section 5), %d of the %d are Supported for every aspect tested, %d are Partially supported (25.3, 25.7, 25.7.1, 25.7.3, 25.7.4, 25.8, 25.9 and 25.10), none is Not supported or Not tested, and %d are introductions or informative.\n\n"
 "The largest gaps: HLC does not diagnose several rules that interface tests wait for. Legal calls of tasks and functions through a generic interface port are errors (`[ERR:DV8504] Null Actual`, BUG-2), the legal `disable` of an `extern forkjoin` task is an error (DL2516, BUG-6), and the legal typedef and localparam access through a generic modport port is an error (BUG-10). "
 "Not reported at all: a connection through a generate block (BUG-1), a hierarchical task definition that is neither extern nor exported (BUG-3), mismatching `extern forkjoin` and parameter-sized prototypes (BUG-4, BUG-5), a continuous assignment from, a relational operator on, and a hierarchical reference inside a virtual interface (BUG-7 to BUG-9), and outside clause 25 the override of a localparam, an unknown parameter name, a duplicate port, the `(.*)` ports of an extern declaration and an input module path destination. "
 "The `[N]` size form of an array range has no left bound in the model (BUG-12). The 19 elaboration errors of 25.5, 25.7, 25.9 and 25.10 are UNVERIFIED because the elaborating option is unknown.\n\n"
 "All counts come from `cov.py lint` (section 1 rows of other clauses apart).") % (R1, c1["Supported"], c1["Partially supported"], c1["Not supported"], c1["Not tested"], c1["UNVERIFIED"], c1["Not applicable"], outside, sup, n5, par, nap)
open(S + "verdict.md", "w", encoding="utf-8").write(verdict + "\n")
print("done", file=sys.stderr)
