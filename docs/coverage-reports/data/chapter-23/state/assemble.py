import re, sys, json
sys.stdout.reconfigure(encoding="utf-8")
D = "D:/Apotelle/davtests/out/coverage-report/chapter-23/state/"
def fix_us(t):
    parts = re.split(r"(`[^`\n]*`)", t)
    out = []
    for p in parts:
        if p.startswith("`") and p.endswith("`") and len(p) > 1:
            out.append(p)
        else:
            out.append(re.sub(r"(?<!\\)_", r"\\_", p))
    return "".join(out)


rd = lambda f: open(D + f, encoding="utf-8").read()
C = json.load(open(D + "counts.json"))
s1c, s5c = C["s1"], C["s5"]

verdict = """**Verdict (Windows only).** HLC 1.84 against the chapter 23 suite at `bd6dd7023`: all 119 programs build. Of 665 cases, **610 PASS, 0 FAIL, 55 SKIPPED, 0 BUILD ERROR, 0 CRASH**. The 55 skips are 14 cases that call `GTEST_SKIP()` unconditionally because HLC breaks the rule they check (TEST-1) and 41 cases gated on the elaborated model, which no run produced. The pass rate overstates conformance: 33 repros of the rules the tests leave out and of the skipped tests show **23 HLC bugs** (section 4), none of them locked in by a passing test. Of the %(R)d requirements of clause 23 (section 1), %(sup)d are supported, %(par)d partially supported, %(ns)d not supported, %(nt)d not tested and %(unv)d UNVERIFIED; %(na)d are informative. One more row covers the 6.6.8 rule that a chapter 23 test asserts: Supported. By subclause (section 5), %(S_sup)d of the %(S)d are Supported for every aspect tested, %(S_par)d are Partially supported (23.2.1, 23.2.2, 23.2.2.1, 23.2.2.4, 23.3.1, 23.3.2, 23.3.2.2, 23.3.2.3, 23.3.2.4, 23.3.3.2, 23.6, 23.8, 23.9, 23.10, 23.10.1, 23.10.2.2 and 23.11), %(S_ns)d are Not supported (23.3.3.5 and 23.5), %(S_nt)d are Not tested (23.3.3, 23.3.3.1, 23.3.3.6, 23.3.3.8, 23.4, 23.7, 23.7.1, 23.8.1 and 23.10.2), %(S_unv)d are UNVERIFIED (23.3.3.7, 23.10.4.1 and 23.10.4.2) and %(S_na)d are introductions.

The largest gaps: HLC checks the declaration rules of ports and parameters well, and few of the connection and hierarchy rules. It accepts `empty_m u2;`, `.*` twice, one port connected twice by name, and a module bound into an interface (BUG-5, BUG-6, BUG-7, BUG-22). It accepts assignments to a variable connected to an output port, a ref port of another type and array connections of the wrong size (BUG-9, BUG-10, BUG-11), and local parameters that are overridden (BUG-19). It builds an extern module as a second module (BUG-12) and does not check it against its module (BUG-13). Legal hierarchical references into named blocks, and calls of a task or function of an enclosing module, do not bind (BUG-14, BUG-16; BUG-14 is the chapter 14 finding). An event port is a syntax error (BUG-1). The instance-level rules (top-level instances, instance arrays, parameter values per instance, generate constructs) need the elaborated model and are UNVERIFIED: 41 cases wait on it, and 14 more skip unconditionally (TEST-1).

All counts come from `cov.py lint` (section 1 rows of other clauses apart).
""" % dict(R=s1c["R"], sup=s1c["sup"], par=s1c["par"], ns=s1c["ns"], nt=s1c["nt"], unv=s1c["unv"], na=s1c["na"],
           S=s5c["S"], S_sup=s5c["sup"], S_par=s5c["par"], S_ns=s5c["ns"], S_nt=s5c["nt"], S_unv=s5c["unv"], S_na=s5c["na"])
open(D + "verdict.md", "w", encoding="utf-8").write(verdict)

s1 = """## 1. LRM requirements: asserted or not

One row per requirement of clause 23, taken from the IEEE 1800-2023 text (pages 728-773); the coverage sheet was used only for topic names. **Asserted by** lists at most 5 test programs, with a glob and its count when there are more; skipped cases are counted next to the program. **HLC reports** is what the run log, the model dump or a repro shows. Status: Supported, Partially supported, Not supported, Not tested, Not applicable, UNVERIFIED. No program asserts the opposite of a requirement. Run-time behaviour (values, initial events) is out of scope and marked Not tested. A requirement that needs the elaborated model (instances, per-instance parameter values, generate constructs, the end of elaboration) is UNVERIFIED, because the elaborating option is unknown (section 7). Of the %(R)d requirements of clause 23, %(sup)d are supported, %(par)d partially supported, %(ns)d not supported, %(nt)d not tested and %(unv)d UNVERIFIED; %(na)d are informative. The last row is a 6.6.8 rule that a chapter 23 test asserts; it is not counted among the %(R)d requirements of clause 23.

| Clause | Requirement | Asserted by | HLC reports | Status |
|---|---|---|---|---|
""" % s1c
s1 += rd("s1_rows.md")
open(D + "s1.md", "w", encoding="utf-8").write(fix_us(s1))

s2 = """## 2. Test inventory

One row per test program, in the order of section 3 (clause order): 119 programs, 665 cases, 55 skipped. **Asserts, in line with the LRM** quotes up to two fixture lines that hold the declaration or instantiation under test, then names the passing cases (the first 8, with a count of the rest); the cases on the module declaration, on the absence of errors after the checked line and on the error count are counted, not named. **Asserts against or differently from the LRM** is a case whose expectation contradicts the standard or does not match HLC's behaviour; for the programs with skipped cases it also says why they are skipped. No case expects the opposite of a requirement. **HLC messages in the run log** quotes every error, warning and note HLC printed in the 2026-12-18 run for the fixture, with the `$Source0N/<fixture>.sv` path cut to line:column; "none" means 0 errors and 0 warnings. In three PA5508 messages the list of expected tokens is cut after five tokens and marked `[token list cut]`. The `[WRN:PA5506] No timescale set` warning of the 37 programs that pass no `-timescale` is left out. **Known issues** points to section 4: BUG = HLC defect, TEST = test defect, OBS = observation. Cases are passed/total.

| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
""" + rd("s2_rows.md")
open(D + "s2.md", "w", encoding="utf-8").write(fix_us(s2))

s3 = """## 3. Build and run

All 119 programs built with 0 errors (ninja, 119 targets), and each test executable ran to its end. Of the 665 cases, 610 PASS, 0 FAIL and 55 SKIPPED. Programs are counted under the IEEE 1800-2023 subclause of their fixture. BUILD ERROR and CRASH are 0 in every row. No subclause has a failing case.

| Clause | Programs | Cases | PASS | FAIL | SKIPPED |
|---|---|---|---|---|---|
""" + rd("s3_table.md") + """
No passing case locks in a bug: the cases that expect an error on an illegal line pass because HLC reports one, and the cases that wait on a bug are skipped. Section 2 names them per program, with HLC's messages.

### Failed tests

None.

### Skipped tests

**Caused by HLC bugs or gaps** (14): each case calls `GTEST_SKIP()` unconditionally, so it stays skipped when the bug is fixed (TEST-1). The Skip message column is the verbatim message without the file path.

| Program | Test | Skip message (verbatim) | What the log shows |
|---|---|---|---|
""" + rd("s3_unc.md") + """
**Needing the elaborated model** (41): each case starts with `if (!m_design->getElaborated())` and skips when the model is not elaborated; no run produced an elaborated model, so what they check is UNVERIFIED. The skip message is "HLC builds a definition model only, with no instance ... to check" or a similar sentence naming the instance, array, parameter value or port width the case checks.

| Program | Cases skipped | Test |
|---|---|---|
""" + rd("s3_gated.md")
open(D + "s3.md", "w", encoding="utf-8").write(s3)

s5 = """## 5. Chapter summary table

Of the %(S)d subclauses of clause 23, %(sup)d are Supported, %(par)d are Partially supported, %(ns)d are Not supported (23.3.3.5 and 23.5), %(nt)d are Not tested, %(unv)d are UNVERIFIED and %(na)d are Not applicable. Supported means every aspect that a test or a repro checked is right and no bug of the subclause affects it; Partially supported means a bug affects part of it and another part works (shown by a test or by a repro control); Not supported means HLC gets every checked aspect wrong; Not tested means no test checks it (a repro may still show HLC's behaviour, named under Result); UNVERIFIED means the evidence needs the elaborated model; Not applicable means informative text. Test(s) lists the programs that assert a requirement of the subclause, with a glob and its count when there are more than 5; a program counted under another subclause in section 3 is named too, and the counts under Result are the cases counted under the subclause. BUG-23 is found by a chapter 23 test (items\\_specify) but breaks 30.5, so the 23.2.4 row names it and keeps its status.

| Clause | Feature | Test(s) | Result | Bug ID | Customer-facing status |
|---|---|---|---|---|---|
""" % s5c + rd("s5_rows.md")
open(D + "s5.md", "w", encoding="utf-8").write(s5)
for f in ("s4.md", "s6.md", "s7.md", "scope.md"):
    t = rd(f)
    open(D + f, "w", encoding="utf-8").write(fix_us(t))
print("ok")
