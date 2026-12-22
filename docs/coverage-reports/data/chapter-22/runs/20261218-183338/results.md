| Clause | Programs | Cases | PASS | FAIL | SKIPPED | BUILD ERROR | CRASH |
|---|---|---|---|---|---|---|---|
| 22.3 | 3 | 33 | 33 | 0 | 0 | 0 | 0 |
| 22.4 | 11 | 92 | 90 | 0 | 2 | 0 | 0 |
| 22.5.1 | 30 | 327 | 308 | 0 | 19 | 0 | 0 |
| 22.5.2 | 2 | 16 | 16 | 0 | 0 | 0 | 0 |
| 22.5.3 | 2 | 14 | 14 | 0 | 0 | 0 | 0 |
| 22.6 | 4 | 29 | 29 | 0 | 0 | 0 | 0 |
| 22.7 | 6 | 44 | 44 | 0 | 0 | 0 | 0 |
| 22.8 | 2 | 18 | 18 | 0 | 0 | 0 | 0 |
| 22.9 | 5 | 26 | 26 | 0 | 0 | 0 | 0 |
| 22.10 | 3 | 14 | 14 | 0 | 0 | 0 | 0 |
| 22.11 | 7 | 74 | 74 | 0 | 0 | 0 | 0 |
| 22.12 | 7 | 45 | 45 | 0 | 0 | 0 | 0 |
| **Total** | **82** | **732** | **711** | **0** | **21** | **0** | **0** |

## Cases not passing

| Program | Case | Status | Message |
|---|---|---|---|
| 22.4--check_included_definitions | CheckIncludedDefinitionsTest.FirstDisplayKeepsMacroTextInsideString | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.4--check_included_definitions/test_22.4--check_included_definitions.cpp:426 / Known HLC gap: Sec 22.5.1 "Macro substitution and argument substitution shall not occur within string literals", but AstPreprocessorWalker::enterPP_String expands `TWO_PLUS_TWO inside the string. |
| 22.4--include_two_in_one_line | IncludeTwoInOneLineTest.SameLineIncludeIsAnErrorOnLine8 | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.4--include_two_in_one_line/test_22.4--include_two_in_one_line.cpp:221 / Known HLC gap: Sec 22.4 "Only white space or a comment may appear on the same line as the `include compiler directive" is not checked; no diagnostic exists for it. |
| 22.5.1--define-expansion_1 | DefineExpansion1Test.ExpansionIsAnInitialWithOneDisplay | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_1/test_22.5.1--define-expansion_1.cpp:363 / HLC Bug: Position for objects inside a macro aren't correct. Fix pending. |
| 22.5.1--define-expansion_10 | DefineExpansion10Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_10/test_22.5.1--define-expansion_10.cpp:656 / HLC Gap: Location information for models embedded inside macros is wrong |
| 22.5.1--define-expansion_11 | DefineExpansion11Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_11/test_22.5.1--define-expansion_11.cpp:643 / HLC Gap: Location information for models embedded inside macros is wrong |
| 22.5.1--define-expansion_13 | DefineExpansion13Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_13/test_22.5.1--define-expansion_13.cpp:631 / HLC Gap: Location information for models embedded inside macros is wrong |
| 22.5.1--define-expansion_14 | DefineExpansion14Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_14/test_22.5.1--define-expansion_14.cpp:666 / HLC Gap: Location information for models embedded inside macros is wrong |
| 22.5.1--define-expansion_15 | DefineExpansion15Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_15/test_22.5.1--define-expansion_15.cpp:671 / HLC Gap: Location information for models embedded inside macros is wrong |
| 22.5.1--define-expansion_16 | DefineExpansion16Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_16/test_22.5.1--define-expansion_16.cpp:671 / HLC Gap: Location information for models embedded inside macros is wrong |
| 22.5.1--define-expansion_17 | DefineExpansion17Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_17/test_22.5.1--define-expansion_17.cpp:681 / HLC Gap: Location information for models embedded inside macros is wrong |
| 22.5.1--define-expansion_19 | DefineExpansion19Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_19/test_22.5.1--define-expansion_19.cpp:519 / HLC Gap: Location information for models embedded inside macros is wrong |
| 22.5.1--define-expansion_2 | DefineExpansion2Test.ExpansionIsAnInitialWithOneDisplay | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_2/test_22.5.1--define-expansion_2.cpp:379 / HLC Bug: Position for objects inside a macro aren't correct. Fix pending. |
| 22.5.1--define-expansion_24 | DefineExpansion24Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_24/test_22.5.1--define-expansion_24.cpp:627 / HLC Gap: Location information for models embedded inside macros is wrong |
| 22.5.1--define-expansion_25 | DefineExpansion25Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_25/test_22.5.1--define-expansion_25.cpp:541 / HLC Gap: Location information for models embedded inside macros is wrong |
| 22.5.1--define-expansion_26 | DefineExpansion26Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_26/test_22.5.1--define-expansion_26.cpp:496 / HLC Gap: Location information for models embedded inside macros is wrong |
| 22.5.1--define-expansion_3 | DefineExpansion3Test.ExpansionIsAnInitialWithOneDisplay | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_3/test_22.5.1--define-expansion_3.cpp:379 / HLC Bug: Position for objects inside a macro aren't correct. Fix pending. |
| 22.5.1--define-expansion_4 | DefineExpansion4Test.ExpansionIsAnInitialWithOneDisplay | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_4/test_22.5.1--define-expansion_4.cpp:366 / HLC Bug: Position for objects inside a macro aren't correct. Fix pending. |
| 22.5.1--define-expansion_5 | DefineExpansion5Test.ExpansionIsAnInitialWithOneDisplay | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_5/test_22.5.1--define-expansion_5.cpp:372 / HLC Bug: Position for objects inside a macro aren't correct. Fix pending. |
| 22.5.1--define-expansion_6 | DefineExpansion6Test.IllegalUsageIsStillRecorded | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_6/test_22.5.1--define-expansion_6.cpp:341 / HLC Task: Improve recovery from parse errors. |
| 22.5.1--define-expansion_7 | DefineExpansion7Test.IllegalUsageIsStillRecorded | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_7/test_22.5.1--define-expansion_7.cpp:342 / HLC Task: Improve recovery from parse errors. |
| 22.5.1--define-expansion_9 | DefineExpansion9Test.ExpandedCodeCarriesTheUsageLine | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-22/22.5.1--define-expansion_9/test_22.5.1--define-expansion_9.cpp:632 / HLC Gap: Location information for models embedded inside macros is wrong |
