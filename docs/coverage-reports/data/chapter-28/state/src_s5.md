## 5. Chapter summary table

@S5COUNTS@ Supported means every aspect that a test checked is right and no bug affects the subclause; Partially supported means a bug affects part of it and another part works (shown by a test or by a repro control); Not supported means HLC gets every checked aspect wrong; Not tested means no test checks it (a repro may still show HLC's behaviour, named under Result); Not applicable means informative text. Test(s) lists the programs counted under the subclause in section 3. Only 28.3.6 has programs (2 programs, 13 cases, 13 PASS); every other subclause rests on repros or on run-time behaviour, so no subclause is Supported.

| Clause | Feature | Test(s) | Result | Bug ID | Customer-facing status |
|---|---|---|---|---|---|
| 28.1 | General | none | Informative | None | Not applicable |
| 28.2 | Overview | none | Informative | None | Not applicable |
| 28.3 | Gate and switch declaration syntax | none | No program is counted under 28.3. Repros r01, r02, r13 and r21: declarations with every part are accepted; instances in a comma-separated list share strength and delay | None | Not tested |
| 28.3.1 | The gate type specification | none | No program is counted under 28.3.1. Repro r01: the 26 keywords of Table 28-1 are accepted and held with a vpiPrimType | None | Not tested |
| 28.3.2 | The drive strength specification | none | No program is counted under 28.3.2. Repros r02 to r12: the forms of the grammar are accepted, a strength on a switch, a single strength, a strength after the delay, a wrong-sided keyword and (highz0, highz1) are syntax errors. Repro r05: (highz1, highz0) is accepted | BUG-1 | Partially supported |
| 28.3.3 | The delay specification | none | No program is counted under 28.3.3. Repros r13 to r20: delay counts per gate type are enforced by the parser, and pullup, pulldown and tran take no delay | None | Not tested |
| 28.3.4 | The primitive instance identifier | none | No program is counted under 28.3.4. Repros r01, r21 and r25: unnamed instances are accepted; an unnamed array is a syntax error | None | Not tested |
| 28.3.5 | The range specification | {E}, {I} (counted under 28.3.6) | No program is counted under 28.3.5; the two programs assert the ranges of module instance arrays. Repros r21 to r23: literal gate ranges are accepted; a parameter or constant expression bound is rejected; two arrays with one name are accepted | BUG-2, BUG-3 | Partially supported |
| 28.3.6 | Primitive instance connection list | {E}, {I} | 2 programs, 13 cases: 13 PASS. The interconnect width rule is checked with CP6009 (4 errors) and the legal fixture gives 0 errors. Repros r26 to r28, r44 and r45: only the first terminal of a gate array and no ordinary port of a module array is checked for width | BUG-4, BUG-5 | Partially supported |
| 28.4 | and, nand, nor, or, xor and xnor gates | none | No program is counted under 28.4. Repros r01, r13 and r14: the keywords and one or two delays are accepted, three delays are a syntax error. Truth tables are run time | None | Not tested |
| 28.5 | buf and not gates | none | No program is counted under 28.5. Repro r29: the outputs of a not or buf gate after the first are marked as inputs in the model | BUG-6 | Partially supported |
| 28.6 | bufif1, bufif0, notif1 and notif0 gates | none | No program is counted under 28.6. Repros r01, r13 and r16: the keywords and up to three delays are accepted, four delays are a syntax error. Truth tables are run time | None | Not tested |
| 28.7 | MOS switches | none | No program is counted under 28.7. Repros r01, r13 and r17: the keywords and up to three delays are accepted, four delays are a syntax error. Truth tables are run time | None | Not tested |
| 28.8 | Bidirectional pass switches | none | No program is counted under 28.8. Repros r29 to r31: the second bidirectional terminal is marked as an input, a real control is accepted, a mix of user-defined net types is accepted and rtran on a user-defined net type is accepted; rtran on vectors is rejected | BUG-7, BUG-8, BUG-9, BUG-10 | Partially supported |
| 28.9 | CMOS switches | none | No program is counted under 28.9. Repros r01, r13 and r27: the keywords, up to three delays and the four terminals are accepted | None | Not tested |
| 28.10 | pullup and pulldown sources | none | No program is counted under 28.10. Repros r01, r02, r12 and r20: one terminal, the strength forms and no delay are enforced by the parser; the values are run time | None | Not tested |
| 28.11 | Logic strength modeling | none | No program is counted under 28.11. Repros r38 to r41: (highz0, highz1) is a syntax error on a continuous assignment and a net declaration; (highz1, highz0) is accepted | BUG-1 | Partially supported |
| 28.12 | Strengths and values of combined signals | none | No program is counted under 28.12. Run-time behaviour | None | Not tested |
| 28.12.1 | Combined signals of unambiguous strength | none | No program is counted under 28.12.1. Run-time behaviour | None | Not tested |
| 28.12.2 | Ambiguous strengths: sources and combinations | none | No program is counted under 28.12.2. Run-time behaviour | None | Not tested |
| 28.12.3 | Ambiguous strength signals and unambiguous signals | none | No program is counted under 28.12.3. Run-time behaviour | None | Not tested |
| 28.12.4 | Wired logic net types | none | No program is counted under 28.12.4. Run-time behaviour | None | Not tested |
| 28.13 | Strength reduction by nonresistive devices | none | No program is counted under 28.13. Run-time behaviour | None | Not tested |
| 28.14 | Strength reduction by resistive devices | none | No program is counted under 28.14. Run-time behaviour | None | Not tested |
| 28.15 | Strengths of net types | none | No program is counted under 28.15. Repro r36: tri0, tri1, supply0 and supply1 are held as net types; the strengths are run time | None | Not tested |
| 28.15.1 | tri0 and tri1 net strengths | none | No program is counted under 28.15.1. Run-time behaviour | None | Not tested |
| 28.15.2 | trireg strength | none | No program is counted under 28.15.2. Repros r32, r33 and r35: charge strengths large, medium and small are held, the default is medium, a wrong keyword and a charge strength on a wire are errors | None | Not tested |
| 28.15.3 | supply0 and supply1 net strengths | none | No program is counted under 28.15.3. Run-time behaviour | None | Not tested |
| 28.16 | Gate and net delays | none | No program is counted under 28.16. Repros r36 and r37: net delays are held, four delays are a syntax error. Which delay applies is run time | None | Not tested |
| 28.16.1 | min:typ:max delays | none | No program is counted under 28.16.1. Repro r42: min:typ:max values, a decreasing triple and parameters are accepted and held | None | Not tested |
| 28.16.2 | trireg net charge decay | none | No program is counted under 28.16.2. Repros r32 and r34: up to three trireg delays are held, four are a syntax error. Charge decay is run time | None | Not tested |
| 28.16.2.1 | Charge decay process | none | No program is counted under 28.16.2.1. Run-time behaviour | None | Not tested |
| 28.16.2.2 | Delay specification for charge decay time | none | No program is counted under 28.16.2.2. Repros r32 and r43: `#(0, 0, 50)` is accepted, `#(,,50)` is a syntax error | None | Not tested |
