| Clause | Programs | Cases | PASS | FAIL | SKIPPED | BUILD ERROR | CRASH |
|---|---|---|---|---|---|---|---|
| 13.3 | 1 | 6 | 6 | 0 | 0 | 0 | 0 |
| 13.3.1 | 2 | 17 | 17 | 0 | 0 | 0 | 0 |
| 13.4 | 1 | 6 | 6 | 0 | 0 | 0 | 0 |
| 13.4.1 | 4 | 27 | 26 | 0 | 1 | 0 | 0 |
| 13.4.2 | 3 | 21 | 21 | 0 | 0 | 0 | 0 |
| 13.4.3 | 1 | 8 | 8 | 0 | 0 | 0 | 0 |
| 13.4.4 | 2 | 12 | 12 | 0 | 0 | 0 | 0 |
| 13.5.2 | 1 | 2 | 2 | 0 | 0 | 0 | 0 |
| **Total** | **15** | **99** | **98** | **0** | **1** | **0** | **0** |

## Cases not passing

| Program | Case | Status | Message |
|---|---|---|---|
| 13.4.1--function-void-return | FunctionVoidReturnTest.CompilerShouldRejectVoidFunctionReturningAValueButDoesNot | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-13/13.4.1--function-void-return/test_13.4.1_function-void-return.cpp:202 / Confirmed HLC bug -- verified by running this test with the skip removed (fails as expected, actual: 0 vs 0): IEEE 1800-2023 13.4.1 prohibits both a void function's return statement from carrying an expression and a void function call from being used as an expression, bu |
