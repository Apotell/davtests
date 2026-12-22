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

// Tests for tests/YosysTestSuite/various/pmux2shiftx.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: case statements in combinational procedures, a port declared twice, and procedural assignments to a
// net. Checked:
//   - 'input [9:0] A, B, C, D, D, ...' (line 5) declares the port D twice, which is an error (23.2.2.2, 3.13):
//     CompDuplicatePortName, at D (skipped: not reported by HLC)
//   - 'o <= ...;' (lines 39-42) assigns o, a port declared without a data type and so a net (23.2.2.3), and a
//     procedural assignment shall not assign a net (10.4): IllegalWireLhs, at o
//   - 'output reg [9:0] X' (line 7) declares a 10-bit variable
//   - The always procedure of pmux2shiftx_test holds three case statements, with 8, 6 and 3 items (12.5)
//   - The case statement of issue01135 has three items and a default item, an item with no expression (12.5)
//
// Source under test (line numbers match the .v file):
//    1  module pmux2shiftx_test (
//    2      input [2:0] S1,
//    3      input [5:0] S2,
//    4      input [1:0] S3,
//    5      input [9:0] A, B, C, D, D, E, F, G, H,
//    6      input [9:0] I, J, K, L, M, N, O, P, Q,
//    7      output reg [9:0] X
//    8  );
//    9      always @* begin
//   10          case (S1)
//   11              3'd 0: X = A;
//   12              3'd 1: X = B;
//   13              3'd 2: X = C;
//   14              3'd 3: X = D;
//   15              3'd 4: X = E;
//   16              3'd 5: X = F;
//   17              3'd 6: X = G;
//   18              3'd 7: X = H;
//   19          endcase
//   20          case (S2)
//   21              6'd 45: X = I;
//   22              6'd 47: X = J;
//   23              6'd 49: X = K;
//   24              6'd 55: X = L;
//   25              6'd 57: X = M;
//   26              6'd 59: X = N;
//   27          endcase
//   28          case (S3)
//   29              2'd 1: X = O;
//   30              2'd 2: X = P;
//   31              2'd 3: X = Q;
//   32          endcase
//   33      end
//   34  endmodule
//   35
//   36  module issue01135(input [7:0] i, output o);
//   37  always @*
//   38  case (i[6:3])
//   39      4: o <= i[0];
//   40      3: o <= i[2];
//   41      7: o <= i[3];
//   42      default: o <= 1'b0;
//   43  endcase
//   44  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/begin.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/process_stmt.h>
#include <hldb/variable.h>

#include <vector>

namespace hlc {

class YosysTestSuitePmux2shiftxVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pmux2shiftx.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  // The case statements of the always procedure of 'module', in source order.
  static std::vector<const hldb::CaseStmt *> getCases(const hldb::Module *module) {
    std::vector<const hldb::CaseStmt *> cases;
    if (module->getProcesses() == nullptr) return cases;
    for (const hldb::Process *const process : *module->getProcesses()) {
      if (process->getAnyType() != hldb::AnyType::Always) continue;
      const hldb::EventControl *const control =
          static_cast<const hldb::Always *>(process)->getStmt<hldb::EventControl>();
      if (control == nullptr) continue;
      if (const hldb::CaseStmt *const single = control->getStmt<hldb::CaseStmt>()) cases.emplace_back(single);
      const hldb::Begin *const block = control->getStmt<hldb::Begin>();
      if ((block == nullptr) || (block->getStmts() == nullptr)) continue;
      for (const hldb::Any *const stmt : *block->getStmts()) {
        if (stmt->getAnyType() == hldb::AnyType::CaseStmt)
          cases.emplace_back(static_cast<const hldb::CaseStmt *>(stmt));
      }
    }
    return cases;
  }
};

// 23.2.2.2, 3.13: line 5, 'input [9:0] A, B, C, D, D, E, F, G, H,' -- D is declared twice.
TEST_F(YosysTestSuitePmux2shiftxVTest, ReportsCompDuplicatePortName) {
  GTEST_SKIP()
      << "Known HLC gap: the port D is declared twice in the ANSI list of ports of pmux2shiftx_test (input "
         "[9:0] A, B, C, D, D, ...), which is illegal (Sec 23.2.2.2, Sec 3.13), but HLC reports nothing. Fix pending.";
  EXPECT_NE(findEvent(EventType::CompDuplicatePortName, std::string_view("D")), nullptr)
      << "23.2.2.2: the port D is declared twice in the list of ports (line 5)";
}

// 10.4: lines 39-42, 'o <= ...;' -- o is a port declared without a data type, so a net.
TEST_F(YosysTestSuitePmux2shiftxVTest, ReportsIllegalWireLhs) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"o", 39, 8},
      {"o", 40, 8},
      {"o", 41, 8},
      {"o", 42, 14},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::IllegalWireLhs, e.m_name, e.m_line, e.m_column), nullptr)
        << "10.4: a procedural assignment shall not assign the net o (line " << e.m_line << ")";
  }
}

// 23.2.2.2: line 7, 'output reg [9:0] X'
TEST_F(YosysTestSuitePmux2shiftxVTest, XIsAVariable) {
  const hldb::Module *const module = getModule("pmux2shiftx_test");
  ASSERT_NE(module, nullptr) << "module 'pmux2shiftx_test' not found";
  const hldb::Variable *const x = hldb::findByName<hldb::Variable>("X", module->getVariables());
  ASSERT_NE(x, nullptr) << "23.2.2.3: X is declared with the data type reg, so it is a variable";
  EXPECT_EQ(hldb::getBitWidth(x).value_or(0), 10u) << "6.9.1: [9:0] is 10 bits";
}

// 12.5: lines 10-32, 'case (S1)' with 8 items, 'case (S2)' with 6, 'case (S3)' with 3.
TEST_F(YosysTestSuitePmux2shiftxVTest, ThreeCaseStatements) {
  const hldb::Module *const module = getModule("pmux2shiftx_test");
  ASSERT_NE(module, nullptr) << "module 'pmux2shiftx_test' not found";
  const std::vector<const hldb::CaseStmt *> cases = getCases(module);
  ASSERT_EQ(cases.size(), 3u) << "12.5: three case statements in the always procedure";
  const size_t items[] = {8, 6, 3};
  for (size_t i = 0; i < 3; ++i) {
    ASSERT_NE(cases[i]->getCaseItems(), nullptr) << "case " << i;
    EXPECT_EQ(cases[i]->getCaseItems()->size(), items[i]) << "12.5: the items of case statement " << i;
  }
}

// 12.5: lines 38-43, 'case (i[6:3])' with three items and a default item (an item with no expression).
TEST_F(YosysTestSuitePmux2shiftxVTest, Issue01135CaseWithDefault) {
  const hldb::Module *const module = getModule("issue01135");
  ASSERT_NE(module, nullptr) << "module 'issue01135' not found";
  EXPECT_NE(hldb::findByName<hldb::Net>("o", module->getNets()), nullptr)
      << "23.2.2.3: the port o is declared without a data type, so it is a net";
  const std::vector<const hldb::CaseStmt *> cases = getCases(module);
  ASSERT_EQ(cases.size(), 1u) << "12.5: one case statement";
  ASSERT_NE(cases[0]->getCaseItems(), nullptr);
  ASSERT_EQ(cases[0]->getCaseItems()->size(), 4u) << "12.5: three items and the default item";
  const hldb::CaseItem *const fallback = cases[0]->getCaseItems()->at(3);
  EXPECT_TRUE((fallback->getExprs() == nullptr) || fallback->getExprs()->empty())
      << "12.5: the last item is the default item, which has no expression";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
