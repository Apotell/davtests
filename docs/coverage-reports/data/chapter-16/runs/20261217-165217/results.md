| Clause | Programs | Cases | PASS | FAIL | SKIPPED | BUILD ERROR | CRASH |
|---|---|---|---|---|---|---|---|
| 16.3 | 6 | 57 | 57 | 0 | 0 | 0 | 0 |
| 16.4 | 8 | 56 | 56 | 0 | 0 | 0 | 0 |
| 16.7 | 3 | 47 | 45 | 0 | 2 | 0 | 0 |
| 16.8 | 1 | 9 | 9 | 0 | 0 | 0 | 0 |
| 16.8.2 | 1 | 2 | 2 | 0 | 0 | 0 | 0 |
| 16.9.2 | 3 | 129 | 129 | 0 | 0 | 0 | 0 |
| 16.9.3 | 5 | 30 | 30 | 0 | 0 | 0 | 0 |
| 16.9.5 | 2 | 14 | 12 | 0 | 2 | 0 | 0 |
| 16.9.6 | 2 | 12 | 10 | 0 | 2 | 0 | 0 |
| 16.9.7 | 1 | 6 | 5 | 0 | 1 | 0 | 0 |
| 16.9.9 | 2 | 8 | 4 | 0 | 4 | 0 | 0 |
| 16.10 | 7 | 42 | 39 | 0 | 3 | 0 | 0 |
| 16.11 | 1 | 6 | 6 | 0 | 0 | 0 | 0 |
| 16.12 | 9 | 66 | 66 | 0 | 0 | 0 | 0 |
| 16.12.7 | 4 | 20 | 20 | 0 | 0 | 0 | 0 |
| 16.12.8 | 1 | 4 | 4 | 0 | 0 | 0 | 0 |
| 16.12.17 | 1 | 11 | 11 | 0 | 0 | 0 | 0 |
| 16.13.1 | 2 | 12 | 12 | 0 | 0 | 0 | 0 |
| 16.14.2 | 3 | 14 | 14 | 0 | 0 | 0 | 0 |
| 16.15 | 4 | 18 | 18 | 0 | 0 | 0 | 0 |
| 16.16 | 1 | 7 | 7 | 0 | 0 | 0 | 0 |
| 16.17 | 3 | 17 | 14 | 0 | 3 | 0 | 0 |
| **Total** | **70** | **587** | **570** | **0** | **17** | **0** | **0** |

## Cases not passing

| Program | Case | Status | Message |
|---|---|---|---|
| 16.7--sequence-uvm | SequenceUvmTest.SequenceExprIsSingleCycleDelay | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.7--sequence-uvm/test_16.7--sequence-uvm.cpp:269 / op->getOpType() != vpiUnaryCycleDelayOp; wrong constant vs. HLC gap not yet determined -- see test_16.7--sequence-and-uvm.cpp. |
| 16.7--sequence-uvm-fail | SequenceUvmFailTest.SequenceExprIsSingleCycleDelayOnReadSignal | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.7--sequence-uvm-fail/test_16.7--sequence-uvm-fail.cpp:261 / op->getOpType() != vpiUnaryCycleDelayOp; wrong constant vs. HLC gap not yet determined -- see test_16.7--sequence-and-uvm.cpp. |
| 16.7--sequence-and-range-uvm | SequenceAndRangeUvmTest.SequenceExprContainsAndOfTwoRangedCycleDelaySubsequences | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.7--sequence-and-range-uvm/test_16.7--sequence-and-range-uvm.cpp:379 / neither 'and' operand's opType equals vpiUnaryCycleDelayOp; same open question as SequenceExprOutermostOperatorIsZeroCycleDelay -- needs the actual opType value to resolve. |
| 16.7--sequence-and-uvm | SequenceAndUvmTest.SequenceExprContainsAndOfTwoCycleDelaySubsequences | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.7--sequence-and-uvm/test_16.7--sequence-and-uvm.cpp:392 / neither 'and' operand's opType equals vpiUnaryCycleDelayOp; same open question as SequenceExprOutermostOperatorIsZeroCycleDelay -- needs the actual opType value to resolve. |
| 16.7--sequence-intersect-uvm | SequenceIntersectUvmTest.SequenceExprIsIntersectOfFixedAndRangedCycleDelaySubsequences | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.7--sequence-intersect-uvm/test_16.7--sequence-intersect-uvm.cpp:283 / nested cycle-delay opType != vpiUnaryCycleDelayOp; wrong constant vs. HLC gap not yet determined -- see test_16.7--sequence-and-uvm.cpp. |
| 16.7--sequence-intersect-uvm-fail | SequenceIntersectUvmFailTest.SequenceExprIsIntersectOfFixedAndRangedCycleDelaySubsequences | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.7--sequence-intersect-uvm-fail/test_16.7--sequence-intersect-uvm-fail.cpp:281 / nested cycle-delay opType != vpiUnaryCycleDelayOp; wrong constant vs. HLC gap not yet determined -- see test_16.7--sequence-and-uvm.cpp. |
| 16.7--sequence-or-uvm | SequenceOrUvmTest.SequenceExprIsOrOfTwoCycleDelaySubsequences | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.7--sequence-or-uvm/test_16.7--sequence-or-uvm.cpp:266 / nested cycle-delay opType != vpiUnaryCycleDelayOp; wrong constant vs. HLC gap not yet determined -- see test_16.7--sequence-and-uvm.cpp. |
| 16.7--sequence-throughout-uvm | SequenceThroughoutUvmTest.SequenceSeqIsIntersectOfFixedAndRangedCycleDelaySubsequences | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.7--sequence-throughout-uvm/test_16.7--sequence-throughout-uvm.cpp:286 / vpiPosedge/vpiUnaryCycleDelayOp opType mismatch; wrong constant vs. HLC gap not yet determined -- see test_16.7--sequence-and-uvm.cpp. |
| 16.7--sequence-throughout-uvm | SequenceThroughoutUvmTest.AssertPropertyIsThroughoutOfGnt2AndSeq | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.7--sequence-throughout-uvm/test_16.7--sequence-throughout-uvm.cpp:309 / assertProp->getProperty() cast/opType for 'throughout' does not match; PropertySpec-wrapper vs. wrong constant not yet determined -- see file header. |
| 16.7--sequence-throughout-uvm-fail | SequenceThroughoutUvmFailTest.SequenceSeqIsSingleCycleDelay | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.7--sequence-throughout-uvm-fail/test_16.7--sequence-throughout-uvm-fail.cpp:237 / vpiPosedge/vpiUnaryCycleDelayOp opType mismatch; wrong constant vs. HLC gap not yet determined -- see test_16.7--sequence-and-uvm.cpp. |
| 16.7--sequence-throughout-uvm-fail | SequenceThroughoutUvmFailTest.AssertPropertyIsThroughoutOfGnt2AndSeq | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.7--sequence-throughout-uvm-fail/test_16.7--sequence-throughout-uvm-fail.cpp:269 / assertProp->getProperty() cast/opType for 'throughout' does not match; PropertySpec-wrapper vs. wrong constant not yet determined -- see file header. |
| 16.10--sequence-local-var | SequenceLocalVarTest.SequenceExprIsCycleDelayedEqualityWithLocalVariable | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.10--sequence-local-var/test_16.10--sequence-local-var.cpp:240 / delayOp->getOpType() != vpiUnaryCycleDelayOp for a binary 'expr ##N expr'; may need vpiCycleDelayOp instead. Fix pending. |
| 16.10--sequence-local-var-fail | SequenceLocalVarFailTest.SequenceExprIsCycleDelayedEqualityWithLocalVariable | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.10--sequence-local-var-fail/test_16.10--sequence-local-var-fail.cpp:234 / delayOp->getOpType() != vpiUnaryCycleDelayOp for a binary 'expr ##N expr'; may need vpiCycleDelayOp instead. Fix pending. |
| 16.10--sequence-local-var-uvm | SequenceLocalVarUvmTest.SequenceExprIsCycleDelayedEqualityWithLocalVariable | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.10--sequence-local-var-uvm/test_16.10--sequence-local-var-uvm.cpp:297 / delayOp->getOpType() != vpiUnaryCycleDelayOp for a binary 'expr ##N expr'; may need vpiCycleDelayOp instead. Fix pending. |
| 16.17--expect | ExpectTest.PropertyExprIsCycleDelayOfAAndB | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.17--expect/test_16.17--expect.cpp:183 / delayOp->getOpType() != vpiUnaryCycleDelayOp; binary cycle-delay opcode is unresolved -- see test_16.7--sequence-and-uvm.cpp. |
| 16.17--expect-uvm | ExpectUvmTest.PropertyExprIsCycleDelayOfReadAndWrite | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.17--expect-uvm/test_16.17--expect-uvm.cpp:287 / delayOp->getOpType() != vpiUnaryCycleDelayOp; binary cycle-delay opcode is unresolved -- see test_16.7--sequence-and-uvm.cpp. |
| 16.17--expect-uvm-fail | ExpectUvmFailTest.PropertyExprIsCycleDelayOfTwoOfReadAndWrite | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-16/16.17--expect-uvm-fail/test_16.17--expect-uvm-fail.cpp:292 / delayOp->getOpType() != vpiUnaryCycleDelayOp; binary cycle-delay opcode is unresolved -- see test_16.7--sequence-and-uvm.cpp. |
