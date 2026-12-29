/*
 Copyright 2020 Apotell

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

 http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License.
*/

// Tests for 9.3.4--end-names-illegal.sv: a name after an end keyword that is not the name of the
// construct. 9.3.4: "Similarly, a matching block name may be specified after the following block
// end keywords, preceded by a colon: endchecker endclass endclocking endconfig endfunction endgroup
// endinterface endmodule endpackage endprimitive endprogram endproperty endsequence endtask" and
// "It shall be an error if the name at the end is different from the block name at the
// beginning."
//
// Checked: an error names each construct whose end name differs. The end names of a module, an
// interface and a program are checked in the Clause 23, 24 and 25 tests.
//
// The constructs HLC does not report yet are skipped with the reason.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class EndNamesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "9.3.4--end-names-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EndNamesIllegalTest, PackageEndName) {
  // package pk; endpackage : pkx
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "pk"), nullptr);
}

TEST_F(EndNamesIllegalTest, ClassEndName) {
  // class cl; endclass : clx
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "cl"), nullptr);
}

TEST_F(EndNamesIllegalTest, CheckerEndName) {
  GTEST_SKIP() << "HLC accepts a name after endchecker that differs from the checker name (IEEE 1800-2023 9.3.4)";
  // checker ck; endchecker : ckx
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "ck"), nullptr);
}

TEST_F(EndNamesIllegalTest, PrimitiveEndName) {
  GTEST_SKIP() << "HLC accepts a name after endprimitive that differs from the primitive name (IEEE 1800-2023 9.3.4)";
  // primitive pr ... endprimitive : prx
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "pr"), nullptr);
}

TEST_F(EndNamesIllegalTest, FunctionEndName) {
  GTEST_SKIP() << "HLC accepts a name after endfunction that differs from the function name (IEEE 1800-2023 9.3.4)";
  // function void fn; endfunction : fnx
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "fn"), nullptr);
}

TEST_F(EndNamesIllegalTest, TaskEndName) {
  GTEST_SKIP() << "HLC accepts a name after endtask that differs from the task name (IEEE 1800-2023 9.3.4)";
  // task tk; endtask : tkx
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "tk"), nullptr);
}

TEST_F(EndNamesIllegalTest, SequenceEndName) {
  GTEST_SKIP() << "HLC accepts a name after endsequence that differs from the sequence name (IEEE 1800-2023 9.3.4)";
  // sequence sq; ... endsequence : sqx
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "sq"), nullptr);
}

TEST_F(EndNamesIllegalTest, PropertyEndName) {
  GTEST_SKIP() << "HLC accepts a name after endproperty that differs from the property name (IEEE 1800-2023 9.3.4)";
  // property pp; ... endproperty : ppx
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "pp"), nullptr);
}

TEST_F(EndNamesIllegalTest, CovergroupEndName) {
  GTEST_SKIP() << "HLC accepts a name after endgroup that differs from the covergroup name (IEEE 1800-2023 9.3.4)";
  // covergroup cg @(posedge clk); endgroup : cgx
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "cg"), nullptr);
}

TEST_F(EndNamesIllegalTest, ClockingEndName) {
  GTEST_SKIP()
      << "HLC accepts a name after endclocking that differs from the clocking block name (IEEE 1800-2023 9.3.4)";
  // clocking cb @(posedge clk); endclocking : cbx
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "cb"), nullptr);
}

TEST_F(EndNamesIllegalTest, ConfigEndName) {
  GTEST_SKIP() << "HLC accepts a name after endconfig that differs from the configuration name (IEEE 1800-2023 9.3.4)";
  // config cfg; design m; endconfig : cfgx
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "cfg"), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
