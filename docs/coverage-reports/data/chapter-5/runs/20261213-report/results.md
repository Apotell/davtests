| Clause | Programs | Cases | PASS | FAIL | SKIPPED | BUILD ERROR | CRASH |
|---|---|---|---|---|---|---|---|
| 5.4 | 1 | 4 | 4 | 0 | 0 | 0 | 0 |
| 5.6 | 2 | 13 | 13 | 0 | 0 | 0 | 0 |
| 5.6.1 | 2 | 20 | 20 | 0 | 0 | 0 | 0 |
| 5.6.3 | 1 | 6 | 6 | 0 | 0 | 0 | 0 |
| 5.6.4 | 13 | 67 | 67 | 0 | 0 | 0 | 0 |
| 5.7.1 | 9 | 130 | 129 | 0 | 1 | 0 | 0 |
| 5.7.2 | 3 | 27 | 27 | 0 | 0 | 0 | 0 |
| 5.8 | 1 | 18 | 11 | 0 | 7 | 0 | 0 |
| 5.9 | 4 | 63 | 63 | 0 | 0 | 0 | 0 |
| 5.9.1 | 1 | 16 | 16 | 0 | 0 | 0 | 0 |
| 5.10 | 4 | 53 | 53 | 0 | 0 | 0 | 0 |
| 5.11 | 3 | 39 | 39 | 0 | 0 | 0 | 0 |
| 5.12 | 5 | 58 | 58 | 0 | 0 | 0 | 0 |
| 5.13 | 2 | 28 | 27 | 0 | 1 | 0 | 0 |
| ? | 5 | 7 | 7 | 0 | 0 | 0 | 0 |
| **Total** | **56** | **549** | **540** | **0** | **9** | **0** | **0** |

## Cases not passing

| Program | Case | Status | Message |
|---|---|---|---|
| 5.7.1--integers-unsized-illegal | IntegersUnsizedIllegal.Compiler_ShouldReportSyntaxErrorForIllegalToken | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-5/5.7.1--integers-unsized-illegal/test_5.7.1--integers-unsized-illegal.cpp:165 / HLC currently recovers '4af' as a string constant with only a warning; IEEE 1800-2023 Annex A.8.7/A.9.3 requires a syntax error since '4af' has no legal token interpretation. |
| 5.8-time-literals | TimeLiterals.Assignment0_1fs_ScaledPerSpec | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-5/5.8-time-literals/test_5.8-time-literals.cpp:197 / Only valid for elaborated model |
| 5.8-time-literals | TimeLiterals.Assignment1_1ps_ScaledPerSpec | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-5/5.8-time-literals/test_5.8-time-literals.cpp:207 / Only valid for elaborated model |
| 5.8-time-literals | TimeLiterals.Assignment2_1ns_ScaledPerSpec | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-5/5.8-time-literals/test_5.8-time-literals.cpp:217 / Only valid for elaborated model |
| 5.8-time-literals | TimeLiterals.Assignment3_1us_ScaledPerSpec | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-5/5.8-time-literals/test_5.8-time-literals.cpp:226 / Only valid for elaborated model |
| 5.8-time-literals | TimeLiterals.Assignment4_1ms_ScaledPerSpec | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-5/5.8-time-literals/test_5.8-time-literals.cpp:235 / Only valid for elaborated model |
| 5.8-time-literals | TimeLiterals.Assignment5_1s_ScaledPerSpec | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-5/5.8-time-literals/test_5.8-time-literals.cpp:244 / Only valid for elaborated model |
| 5.8-time-literals | TimeLiterals.Assignment6_2p1ms_ScaledPerSpec | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-5/5.8-time-literals/test_5.8-time-literals.cpp:271 / Only valid for elaborated model |
| 5.13-builtin-methods-arrays | BuiltinMethodsArrays.SizeCallOnFixedArrayIsReported | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-5/5.13-builtin-methods-arrays/test_5.13-builtin-methods-arrays.cpp:240 / a method call on a resolved receiver without a callee is only reported as LintNullActual: HLC does not resolve every method of a receiver's type yet |
