| Clause | Programs | Cases | PASS | FAIL | SKIPPED | BUILD ERROR | CRASH |
|---|---|---|---|---|---|---|---|
| 12.4 | 2 | 18 | 18 | 0 | 0 | 0 | 0 |
| 12.4.1 | 1 | 10 | 10 | 0 | 0 | 0 | 0 |
| 12.4.2 | 3 | 27 | 27 | 0 | 0 | 0 | 0 |
| 12.5 | 1 | 10 | 10 | 0 | 0 | 0 | 0 |
| 12.5.1 | 2 | 22 | 22 | 0 | 0 | 0 | 0 |
| 12.5.2 | 1 | 11 | 11 | 0 | 0 | 0 | 0 |
| 12.5.4 | 1 | 9 | 9 | 0 | 0 | 0 | 0 |
| 12.6.1 | 3 | 36 | 30 | 0 | 6 | 0 | 0 |
| 12.6.2 | 1 | 8 | 7 | 0 | 1 | 0 | 0 |
| 12.6.3 | 1 | 9 | 9 | 0 | 0 | 0 | 0 |
| 12.7.1 | 1 | 9 | 9 | 0 | 0 | 0 | 0 |
| 12.7.2 | 1 | 7 | 7 | 0 | 0 | 0 | 0 |
| 12.7.3 | 2 | 13 | 13 | 0 | 0 | 0 | 0 |
| 12.7.4 | 1 | 8 | 8 | 0 | 0 | 0 | 0 |
| 12.7.5 | 1 | 8 | 8 | 0 | 0 | 0 | 0 |
| 12.7.6 | 1 | 7 | 7 | 0 | 0 | 0 | 0 |
| 12.8 | 4 | 36 | 36 | 0 | 0 | 0 | 0 |
| **Total** | **27** | **248** | **241** | **0** | **7** | **0** | **0** |

## Cases not passing

| Program | Case | Status | Message |
|---|---|---|---|
| 12.6.1--case_pattern | CasePatternTest.FirstItemDisplayReferencesPatternBoundV | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-12/12.6.1--case_pattern/test_12.6.1_case_pattern.cpp:245 / Confirmed HLC bug -- verified by running this test with the skip removed (fails as expected): IEEE 1800-2023 12.6.1 requires the 'v' in this item's $display to resolve to the AnyPattern declared by 'tagged a '{.v, 0}', but HLC never binds a pattern-identifier reference back to its decla |
| 12.6.1--case_pattern | CasePatternTest.FourthItemDisplayReferencesPatternBoundV | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-12/12.6.1--case_pattern/test_12.6.1_case_pattern.cpp:293 / Confirmed HLC bug -- verified by running this test with the skip removed (fails as expected): same pattern-identifier binding gap as FirstItemDisplayReferencesPatternBoundV, confirmed here for item 4's 'tagged c '{0, .v}' pattern too -- not a one-off, the binding step is missing for eve |
| 12.6.1--casex_pattern | CasexPatternTest.FirstItemDisplayReferencesPatternBoundV | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-12/12.6.1--casex_pattern/test_12.6.1_casex_pattern.cpp:229 / Confirmed HLC bug -- verified by running this test with the skip removed (fails as expected): the 'v' in this item's $display never resolves to the AnyPattern declared by 'tagged a '{.v, 4'b00?x}' -- same pattern-identifier binding gap confirmed in 12.6.1--case_pattern.cpp. Tracked, n |
| 12.6.1--casex_pattern | CasexPatternTest.FourthItemDisplayReferencesPatternBoundV | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-12/12.6.1--casex_pattern/test_12.6.1_casex_pattern.cpp:275 / Confirmed HLC bug -- verified by running this test with the skip removed (fails as expected): same pattern-identifier binding gap as FirstItemDisplayReferencesPatternBoundV, confirmed here for item 4's 'tagged c '{4'h??0x, .v}' pattern too. Tracked, not yet fixed by the compiler. |
| 12.6.1--casez_pattern | CasezPatternTest.FirstItemDisplayReferencesPatternBoundV | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-12/12.6.1--casez_pattern/test_12.6.1_casez_pattern.cpp:230 / Confirmed HLC bug -- verified by running this test with the skip removed (fails as expected): the 'v' in this item's $display never resolves to the AnyPattern declared by 'tagged a '{.v, 4'bzz0?}' -- same pattern-identifier binding gap confirmed in 12.6.1--case_pattern.cpp/casex_patte |
| 12.6.1--casez_pattern | CasezPatternTest.FourthItemDisplayReferencesPatternBoundV | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-12/12.6.1--casez_pattern/test_12.6.1_casez_pattern.cpp:276 / Confirmed HLC bug -- verified by running this test with the skip removed (fails as expected): same pattern-identifier binding gap as FirstItemDisplayReferencesPatternBoundV, confirmed here for item 4's 'tagged c '{4'hz00?, .v}' pattern too. Tracked, not yet fixed by the compiler. |
| 12.6.2--if_pattern | IfPatternTest.TrueArmDisplayReferencesPatternBoundV | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-12/12.6.2--if_pattern/test_12.6.2_if_pattern.cpp:197 / Confirmed HLC bug -- verified by running this test with the skip removed (fails as expected): the 'v' in the true-arm $display never resolves to the AnyPattern declared by 'tagged a '{4'b01zx, .v}' -- same pattern-identifier binding gap already confirmed in 12.6.1--case_pattern.cpp/casex_pa |
