import re
def rd(f): return open(f, encoding="utf-8").read()
def wr(f, s): open(f, "w", encoding="utf-8", newline="\n").write(s)
# ---- s1
wr("s1.md", """## 1. LRM requirements: asserted or not

One row per requirement of clause 27, taken from the IEEE 1800-2023 text (pages 818-828); the coverage sheet was used only for topic names. **Asserted by** lists at most 5 test programs, with the skipped or failing cases that matter after a colon; **AGAINST THE STANDARD** would mark a program whose cases expect the opposite of the requirement, and no chapter 27 program does. **HLC reports** is what the run log, the model dump, a repro (`r01` to `r23`) or a variant (`v1` to `v12`, one-line runs that are not repros) shows. Status: Supported, Partially supported, Not supported, Not tested, Not applicable, UNVERIFIED. Generate constructs are expanded only by elaboration, so every rule about instances, values at elaboration and generated names is UNVERIFIED: the elaborating option is unknown (section 7), and HLC's default flow builds the definition model only. What the model shows (the generate scopes, the genvars, the names and bindings, the items in a block) and what HLC rejects are in scope. Clause 27 has no run-time behaviour. The last row is an Annex A.1.7 rule that a chapter 27 test asserts; it is not counted among the 63 requirements of clause 27.

""" + rd("s1_rows.md"))
# ---- s2
wr("s2.md", """## 2. Test inventory

One row per test program, in the order of section 3: 65 programs, 270 cases (the program that does not build has none). **Asserts, in line with the LRM** quotes the fixture lines that hold the construct under test, then names the passing cases (the first 8, with a count of the rest); cases on the error count, the syntax-error count or the module header are counted, not named; a skipped or failing case is named with the reason. **Asserts against or differently from the LRM** is a case whose expectation contradicts the standard, a test tagged with a subclause that does not hold its rule, or a program that cannot be built. **HLC messages in the run log** quotes every error and warning HLC printed in the 2026-12-18 run for the fixture, with the `$Source01/<fixture>.sv` path cut to line:column; “none” means 0 errors and 0 warnings. A syntax error lists 'expecting' tokens: the list is cut after its first three tokens, as section 3 says. Every `.hlc` file passes `-timescale=1ns/1ns -d ast -d db`, and 65 of 65 also `-nobuiltin`. **Known issues** points to section 4: BUG = HLC defect, TEST = test defect, OBS = observation. Cases are passed/total. The `[NTE:CP5810]` notes are quoted; the top-module notes are left out.

| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
""" + rd("s2_rows.md"))
# ---- s5
wr("s5.md", """## 5. Chapter summary table

Of the 6 subclauses of clause 27, 0 are Supported, 4 are Partially supported (27.2, 27.3, 27.4 and 27.5), 0 are Not supported, 0 are Not tested, 1 is UNVERIFIED (27.6) and 1 is Not applicable (27.1). Supported means every aspect that a test checked is right and no bug affects the subclause; Partially supported means a bug affects part of it and another part works (shown by a test or by a repro control); Not supported means HLC gets every checked aspect wrong; Not tested means no test checks it; UNVERIFIED means the evidence needs the elaborated model; Not applicable means informative text. Test(s) lists the programs counted under the subclause in section 3, with a glob and its count when there are more than 5, and the counts under Result are the cases counted under the subclause. No subclause is Supported: each has a bug that a repro or a skipped test shows. 27.2 holds the program test of BUG-20, which breaks Annex A.1.7; the bug does not lower the status.

""" + rd("s5_rows.md"))
# ---- s3
wr("s3.md", """## 3. Build and run

64 of the 65 programs built (ninja, 65 targets, 10 compiler errors, all in the test file of 27.2--gen\\_in\\_program, see below), and the 64 test executables ran: 62 exited with code 0 and 2 with code 1, the two programs with a failing case. Of the 270 cases, 235 PASS, 2 FAIL and 33 SKIPPED; the program that did not build has no cases and counts as 1 BUILD ERROR. No program crashed. Programs are counted under their IEEE 1800-2023 subclause (section 7): 27.2--gen\\_in\\_checker, 27.2--gen\\_in\\_interface and 27.2--gen\\_interface\\_modport\\_err are counted under 27.3 (TEST-2).

| Clause | Programs | Cases | PASS | FAIL | SKIPPED | BUILD ERROR | CRASH |
|---|---|---|---|---|---|---|---|
| 27.2 | 7 | 35 | 34 | 1 | 0 | 1 | 0 |
| 27.3 | 11 | 41 | 36 | 0 | 5 | 0 | 0 |
| 27.4 | 27 | 113 | 94 | 0 | 19 | 0 | 0 |
| 27.5 | 16 | 65 | 59 | 1 | 5 | 0 | 0 |
| 27.6 | 4 | 16 | 12 | 0 | 4 | 0 | 0 |
| **Total** | **65** | **270** | **235** | **2** | **33** | **1** | **0** |

No passing case locks in a bug: every skipped or failing case that touches a bug expects the right behaviour, and the passing cases check what HLC models correctly. Section 2 names the cases per program, with HLC's messages. A syntax error of HLC lists every token it expects; the lists in the syntax-error messages of the programs 27.2--gen\\_block\\_port\\_decl\\_err, 27.2--gen\\_block\\_specify\\_err, 27.2--gen\\_block\\_specparam\\_err and 27.3--gen\\_region\\_no\\_endgenerate\\_err are cut after the first three tokens in sections 1 and 2.

### Build error

| Program | Compiler errors (path cut to line:column) | Cause |
|---|---|---|
| 27.2--gen\\_in\\_program | 10 errors at lines 82, 83, 84, 106, 107, 108, 124, 125, 126 and 154, each `error: no member named 'getGenStmts'` on a program | A test defect that meets a model gap: the test reads the generate constructs of a program with `getGenStmts()`, and the Program class of the model in this suite has no such member. The model really does not hold them: BUG-20 (repro r19) shows the program in the dump without its generate constructs. TEST-1 |

### Failed tests

| Program | Test | Message (verbatim, path cut) |
|---|---|---|
| 27.2--gen\\_block\\_decl\\_items | GenBlockDeclItemsTest.CompilesWithoutErrors | `test_27.2--gen_block_decl_items.cpp:283` Expected equality of these values: `stats.m_errors` Which is: 3, expected 0 |
| 27.5--gen\\_case\\_in\\_case | GenCaseInCaseTest.CompilesWithoutErrors | `test_27.5--gen_case_in_case.cpp:199` Expected equality of these values: `stats.m_errors` Which is: 2, expected 0 |

Both failures are HLC bugs, not test defects: the fixtures are legal SystemVerilog, and HLC prints model-consistency errors for them. GenBlockDeclItemsTest.CompilesWithoutErrors fails on the 3 DL2516 errors of a covergroup, a property declaration and a let declaration in a generate block (BUG-1, repro r20). GenCaseInCaseTest.CompilesWithoutErrors fails on the 2 DL2516 errors of a case-generate and an if-generate directly in a case item (BUG-16, repro r21).

### Skipped tests

33 cases are skipped. 23 wait for an HLC fix and are shown by a repro, 8 need the elaborated model, and 2 expect an error where HLC gives a warning. No skip is an unconditional skip of a check that HLC could make: the 8 elaboration skips are gated on `getElaborated()`, and the 25 other skips call `GTEST_SKIP()` with the message “Fix pending.” for a defect that a repro shows (TEST-3 for the 2 that expect more than the standard says). No chapter 27 case needs a simulator.

**Caused by HLC bugs** (23): the skip message is quoted with the path of the test file cut.

| Program | Test | Skip message (verbatim) | What the log shows |
|---|---|---|---|
""" + rd("s3_bs.md") + """
**Needing the elaborated model** (8): each case is gated on `getElaborated()` and no run produced an elaborated model, so each rule is UNVERIFIED.

| Program | Test | Skip message (verbatim) |
|---|---|---|
""" + rd("s3_el.md") + """
**Expecting an error where HLC warns** (2): the skip message says HLC only warns; the standard says the declarations of an unnamed block “cannot be referenced using hierarchical names” and does not call it an error (interpretation, TEST-3, OBS-4).

| Program | Test | Skip message (verbatim) | What the log shows |
|---|---|---|---|
""" + rd("s3_ot.md"))
# ---- s4
wr("s4.md", """## 4. Failure analysis

The chapter 27 evidence shows 20 HLC bugs: 19 against clause 27 rules and 1 against an Annex A.1.7 rule that a chapter 27 test asserts (BUG-20). Two of them are shown by failing tests (BUG-1 and BUG-16) and 16 by skipped tests that wait for a fix; BUG-3 has no test, and the test of BUG-20 does not build. No passing test locks in a bug, and none is UNVERIFIED. Bugs are numbered by the clause of the rule each one breaks, the bug of another clause last. TEST-n and OBS-n follow the program order of section 2, then the repros and variants.

### Bugs in HLC (ready to file as issues)

Each repro is a minimal `.sv` file under `repro/<id>/` in the evidence folder, with its `.hlc` file (`-wd . -timescale=1ns/1ns -d db <id>.sv`) and `out/hlc.log`, run as `hlc.exe -wd <dir> -o <dir>/out -f <id>.hlc -nostdout`; line numbers below refer to the `.sv` file. Where a line is marked as the control, HLC handles it correctly, which shows the construct is accepted and only the stated case is missed. The folder `variants/` holds the one-line runs v1 to v12 (source, log and a line in `summary.txt`); they are not repros. PA5508 syntax messages count columns from 0 (OBS-1); all other messages count from 1. The expected-token list of a syntax error is cut after three tokens. Every bug was seen in HLC's default flow; whether the still-unnamed elaborating option changes any of them is UNVERIFIED. Of the 23 repros, r15 and r22 show behaviour that is not a bug (OBS-4 and section 1), and the other 21 show the 20 bugs below (BUG-6 has two).

""" + rd("s4_bugs.md") + """
### Evidence for each bug

BUG-1 to BUG-7 and BUG-9 to BUG-19 are shown in full in the table above: each repro's log has no message for the illegal line (BUG-3: only a DV8514 warning), or the two DL2516 errors of BUG-1 and BUG-16 are quoted. BUG-8 and BUG-20 need more.

#### BUG-8: the loop index inside a loop generate block binds the genvar

- Test: 27.4--gen\\_for\\_implicit\\_localparam (3 cases), 27.4--gen\\_for\\_chain\\_ref, 27.4--gen\\_for\\_dependent\\_bound and 27.4--gen\\_for\\_gray2bin, all skipped with “HLC binds the loop index used inside a loop generate block to the genvar”.
- Evidence: repro r06, dump `out/hlc.log`. The block blk holds one Parameter, K, with `vpiLocalParam: true`, and nothing named i. The reference `i` of K's value, `w[i]` and `blk[2].i` each end in the genvar (dump lines 250-254, 273-277 and 159-164). The full name of the reference in `w[i]` is `m.blk.i`, a name inside the block, yet its actual is the genvar.
- LRM: 27.4, “any reference to this name inside the loop generate block will be a reference to the localparam, not to the genvar”.
- Component: definition model and binding. Coverage: five programs, all skipped.
- Open point: whether the HLDB model leaves this to elaboration on purpose is for the report owner to decide (section 7).

```
Parameter name:K start:5:20 end:5:21:
  vpiLocalParam: true
  vpiExpr RefObj name:i start:5:24 end:5:25:
    vpiFullName: m.blk.K.i
    vpiActual: GenVar name:i
...
vpiIndex RefObj name:i start:6:14 end:6:15:
  vpiFullName: m.blk.i
  vpiActual: GenVar name:i
```

#### BUG-20: a program drops its generate constructs

- Test: 27.2--gen\\_in\\_program does not build (TEST-1); its 8 cases would check the generate constructs of a program.
- Evidence: repro r19 and variants v1 to v8. `program prg` with an if-generate, a loop generate, an initial block and `$info` gives `[ERR:DV8513] Found 30 weak node(s).`; its dump (lines 36-112) holds `vpiParameter`, `vpiProcess` (the initial block) and `vpiPort` and no generate statement and no `$info` call. The same text as a module (v1) gives no message, and a program with only an initial block, only a parameter or only a `$display` (v6, v7, v8) gives none either. Each generate construct (v2, v3, v5) and `$info` alone (v4) gives DV8513. The reference `two.cnt` in the initial block is not bound (`[WRN:DV8514] 8:11` and `8:15`).
- LRM: Annex A.1.7, `program_generate_item`; 27.2 “Generate constructs are used to either conditionally or multiply instantiate generate blocks into a model.”
- Component: definition model. Coverage: 27.2--gen\\_in\\_program, not built.

### Test defects

| ID | Program / case | Defect | Fix |
|---|---|---|---|
| TEST-1 | 27.2--gen\\_in\\_program, the whole program | The test does not compile. It calls `getGenStmts()` on a program (lines 82-84, 106-108, 124-126 and 154), and the Program class of the model in this suite has no such member, so the program is a BUILD ERROR and none of its 8 cases runs | Build the program only when the model has the member, or skip it until BUG-20 is fixed; the cases then run and fail on the missing constructs |
| TEST-2 | 27.2--gen\\_in\\_checker, 27.2--gen\\_in\\_interface, 27.2--gen\\_interface\\_modport\\_err | Tagged 27.2, but the rule each asserts is footnote 35 of Syntax 27-1, which is in 27.3 (the headers cite “Syntax 27-1, footnote 35”) | Rename them `27.3--gen_in_checker`, `27.3--gen_in_interface` and `27.3--gen_interface_modport_err`; this report counts them under 27.3 through its clause map |
| TEST-3 | 27.4--gen\\_for\\_unnamed\\_hier\\_ref\\_err and 27.5--gen\\_cond\\_unnamed\\_hier\\_ref\\_err, case ReportsError | The skip text expects an error for a hierarchical reference into an unnamed block (“which is an error”); 27.4 and 27.5 say only that the declarations “cannot be referenced using hierarchical names other than from within the hierarchy”, and HLC does give a diagnostic, the warning DV8514 (interpretation) | Expect a diagnostic on the reference line (the warning is enough) or state the reading in the header; do not skip the case as waiting for a fix |

### Observations

| ID | Program | Observation |
|---|---|---|
| OBS-1 | 27.2--gen\\_block\\_port\\_decl\\_err, 27.2--gen\\_block\\_specify\\_err, 27.2--gen\\_block\\_specparam\\_err, 27.3--gen\\_region\\_no\\_endgenerate\\_err | The illegal construct is reported as a syntax error (PA5508) with a very long expected-token list. The column counts from 0: `input` is at column 5 of line 26 and is reported as 26:4. The missing `endgenerate` is reported as `27:` with a line and no column, and the specify block gives a second error at its `end` (30:2) and the specparam a second at 26:16 |
| OBS-2 | 27.2--gen\\_block\\_specify\\_err, 27.5--gen\\_case\\_adder, 27.5--gen\\_if\\_multiplier | The fixtures declare ports as `output b`, `output co, sum` or `output [product_width-1:0] product`; HLC prints 1, 8 and 2 `[NTE:CP5810] Implicit port type (wire)` notes. They are notes, and the ports are legal |
| OBS-3 | 27.4--gen\\_for\\_genvar\\_undeclared\\_err | Each of the 4 uses of the undeclared index `k` on line 25 gets a `[WRN:DV8514] Failed to bind "k".` and a `[ERR:CP5828] Undefined variable "k".`: 8 messages for one mistake |
| OBS-4 | 27.4--gen\\_for\\_unnamed\\_hier\\_ref\\_err, 27.5--gen\\_cond\\_unnamed\\_hier\\_ref\\_err | A reference into an unnamed block gives only `[WRN:DV8514] Failed to bind "genblk1".` and one for the member, with no error. `genblk1` is the external name of 27.6 and exists only after elaboration (repro r15 shows the same for `genblk2`). 27.4 and 27.5 say the declarations “cannot be referenced”, not that it is an error (interpretation), so either outcome is acceptable and HLC chose a warning |
| OBS-5 | none (variant v12) | A legal `extern function void f();` in a generate block of an interface gets `[WRN:DV8514] 3:12: Failed to bind "f".` on the legal line; no test covers it |
""")
def fix(s):
    parts = re.split(r"(`[^`\n]*`)", s)
    for i in range(0, len(parts), 2):
        parts[i] = re.sub(r"(?<![\\\w`])([a-z][a-z0-9]*(?:_[a-z0-9]+)+)\b", r"`\1`", parts[i])
    return "".join(parts)
for f in ["s1.md", "s2.md", "s3.md", "s4.md", "s5.md"]:
    wr(f, fix(rd(f)))
