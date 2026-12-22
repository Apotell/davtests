## 4. Failure analysis

The chapter 24 evidence shows 9 HLC bugs, all against clause 24 rules. Every chapter 24 test passes and none of them locks in a bug: all 9 bugs were found with repros (34 repro files, r01 to r34; 13 of them show a bug and the others show correct HLC behaviour or serve as controls) and show in no test's run log. None is UNVERIFIED. Bugs are numbered by the clause of the rule each one breaks. TEST-n and OBS-n follow the program order of section 2, then the repros in clause order.

### Bugs in HLC (ready to file as issues)

Each repro is a minimal `.sv` file under `repro/<id>/` in the evidence folder, with its `.hlc` file (`-wd . -timescale=1ns/1ns -d db <id>.sv`) and `out/hlc.log`, run as `hlc.exe -wd <dir> -o <dir>/out -f <id>.hlc -nostdout`; line numbers below refer to the `.sv` file. Where a line is marked as the control, HLC handles it correctly, which shows the construct is accepted and only the stated case is missed. PA5508 syntax messages count columns from 0 (OBS-3); all other messages count from 1. Every bug was seen in HLC's default flow; whether the still-unnamed elaborating option changes any of them is UNVERIFIED.

| ID | Issue title | Clause | Repro | Expected (standard) | Actual (HLC log and model dump) | Component | Covered by a test? |
|---|---|---|---|---|---|---|---|
| BUG-1 | An illegal item inside a program generate construct is accepted | 24.3 | r11: `always @(x) x = 0;` inside `if (1) begin : g_bad` (line 8); r12: the instance `leaf l1 ();` inside a `for` generate (line 9). Controls: the legal `initial` blocks of the same programs (r11 line 5, r12 line 6) | Syntax 24-1 rule 5: "It shall be illegal for a program_generate_item to include any item that would be illegal in a program_declaration outside a program_generate_item." A program shall not contain `always` procedures or instances of modules (24.3) | No message for lines 8 and 9. Each file only gets `[ERR:DV8513] Found N weak node(s).` (22 in r11, 32 in r12), which the legal generate blocks get too (BUG-2) | Semantic checks | No. New should-fail test needed |
| BUG-2 | A legal conditional, loop or generate-region item in a program gets a model-consistency error | 24.3 | r30: `if (1) begin : g_if initial x = 1; end` (lines 4-6); r31: `for (genvar i = 0; i < 2; i++) begin : g_loop initial ; end` (lines 3-5); r32: `generate initial x = 1; endgenerate` (lines 4-6). Control: r34, the same three constructs in a module | Syntax 24-1: `program_generate_item ::= loop_generate_construct`, `conditional_generate_construct`, `generate_region`, `elaboration_severity_system_task`; each is legal in a program | r30: `[ERR:DV8513] Found 10 weak node(s).`, r31: `[ERR:DV8513] Found 15 weak node(s).`, r32: `[ERR:DV8513] Found 6 weak node(s).`; r34: 0 errors, 0 warnings. The model is built, but the run reports an error for legal code | Definition model | No. New test needed |
| BUG-3 | The elaboration severity task `$info` in a program gets a model-consistency error | 24.3 | r33: `$info("program level");` (line 4). Control: `$info("module level");` in module top (line 2) and r34 line 12 | Syntax 24-1: `program_generate_item ::= ... elaboration_severity_system_task` | `[ERR:DV8513] Found 1 weak node(s).` for the program; the module's `$info` gives no message | Definition model | No. New test needed |
| BUG-4 | A reference to a program signal from module code is accepted | 24.3 | r18: `y = p.x;` (line 16), `p.x = 3;` (line 17) and `assign w = p.x;` (line 19) in module top. Controls: `p.x = 2;` in program q (line 10) and `z = top.y;` (line 11) | "References to program signals from outside any program block shall be an error." | No message for lines 16, 17 and 19 (only the CP5815 warnings for programs p and q) | Semantic checks | No. New should-fail test needed |
| BUG-5 | An anonymous program may contain a hierarchical reference to another program scope | 24.3 | r19: `return top.p.x;` in function g2 of the anonymous program (line 16), where p is a program. Controls: `return top.y;` (line 13) and `initial p.x = 2;` in the named program q (line 8) | "However, anonymous programs shall not contain hierarchical references to other program scopes." | No message for line 16 | Semantic checks | No. New should-fail test needed |
| BUG-6 | A call of a task or function of a named program from module code is accepted | 24.5 | r20: `p.tp();` (line 25) and `v = p.fp();` (line 26) in the initial block of module top. Controls: program q calls `tm();`, `a = fm();`, `p.tp();` and `a = p.fp();` (lines 18-21); r21 shows the check exists for an anonymous program | "Calling program subroutines from within design modules is illegal and shall result in an error." | No message for lines 25 and 26. For an anonymous program r21 reports `[ERR:CP6016] 18:5: "pt" is declared in an anonymous program and cannot be referenced outside a program.` | Semantic checks | No. New should-fail test needed |
| BUG-7 | A name declared outside an anonymous program may repeat a name declared inside it | 24.6 | r22: `int f;` (line 7) after the anonymous program's `function int f();` in package pkg; r23: `int f;` (line 6) in the compilation unit. Interpretation: the NOTE is read as a requirement | 24.6 NOTE: "attempting to declare another identifier with the same name outside the anonymous program block will generate an error. This occurs because the identifier shares the same name space within the scope of the surrounding package or compilation unit." | No message for either file (0 errors, 0 warnings) | Semantic checks | No. 24.6--anonymous\_program\_in\_package and 24.6--anonymous\_program\_in\_unit show the shared name space but declare no clashing name. New should-fail test needed |
| BUG-8 | An interface class in an anonymous program is a syntax error | 24.6 | r26: `interface class ic;` inside `program;` (lines 8-10). Controls: `class c;` in the same program (line 6) and `interface class ic0;` in the package (line 2) | Syntax 24-2: `anonymous_program_item` includes `interface_class_declaration` | `[SNT:PA5508] 8:4: Syntax error: extraneous input 'interface' expecting {';', 'endprogram', 'virtual', 'class', 'function', 'covergroup', 'task', HLC_MACRO_NOT_DEFINED},` then a second syntax error for `endprogram` at 11:2 | Parser | No. New test needed |
| BUG-9 | An out-of-block class constructor in an anonymous program is an error | 24.6 | r29: `class c; extern function new(); endclass` and `function c::new(); endfunction` inside `program;` (lines 9-15). Control: the same pair in package pkg1 (lines 1-7) | Syntax 24-2: `anonymous_program_item` includes `class_constructor_declaration`; the constructor follows its class in the same scope | `[ERR:CP5917] 13:5: Out-of-block declaration must follow its class in the same scope: new.` | Semantic checks | No. New test needed |

### Evidence for each bug

BUG-4 to BUG-9 are shown in full in the table above: for BUG-4 to BUG-7 the repro's log has no message for the illegal line, and for BUG-8 and BUG-9 the quoted message is on a legal line. BUG-1 to BUG-3 need two notes.

#### BUG-1: why r11 and r12 do not count as checked

- Test: none.
- Evidence: r11 and r12 hold a legal block and an illegal block in one program, and HLC prints one DV8513 error for the file. Its weak-node count is 22 and 32; with only the legal block (r30, r31) it is 10 and 15. The count is not tied to a line.
- LRM: Syntax 24-1 rule 5, quoted in the table.
- Root cause: not known; the DV8513 error is a model-consistency error that every generate construct in a program triggers (BUG-2), so it does not show that HLC found the illegal item.
- Component: Semantic checks.
- Coverage: no test.

#### BUG-2 and BUG-3: legal generate items fail only in a program

- Test: none.
- Evidence: r34 holds an `if`, a `for`, a generate region and `$info` in a module with 0 errors and 0 warnings; the same constructs in a program (r30, r31, r32, r33) get the DV8513 error.
- LRM: Syntax 24-1, quoted in the table.
- Root cause: not known.
- Component: Definition model.
- Coverage: no test; the four chapter 24 programs have no generate item.

### Test defects

None. No chapter 24 case expects the opposite of a requirement, locks in a bug or is skipped. The coverage gaps are in section 1 (rows with "none" under Asserted by).

### Observations

| ID | Program | Observation |
|---|---|---|
| OBS-1 | 24.6--anonymous\_program\_in\_unit | HLC warns `[WRN:CP5815] 29:9: Using programs is discouraged "test", programs are obsoleted by UVM.` for every named program (all repros with a named program print it). The LRM has no such rule; the case ProgramUsageWarning asserts it. The anonymous programs get no warning |
| OBS-2 | Repros r02, r08, r09 | A syntax error inside a program leaves follow-on messages: r02 also reports `[ERR:CP5828] 4:14: Undefined variable "x".` and two more undefined-variable errors for `x` (lines 4 and 5), and a second syntax error at `endprogram`. The illegal construct is reported; the extra messages only add noise |
| OBS-3 | Repros r02 to r05, r13 to r15, r24 to r26 | PA5508 syntax messages count columns from 0 (r02: `always` in column 5 of line 4 is reported as 4:4); all other messages count from 1 |
| OBS-4 | r28 | HLC gives no warning for `$exit();` called from a module's initial block (line 6) or task (line 3). The LRM says such a call "shall be ignored, and a warning may be issued", so either outcome is acceptable |
