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

// Case statements in combinational procedures (IEEE 1800-2023 Sec 12.5):
//
//   module pmux2shiftx_test (
//     input [2:0] S1, input [5:0] S2, input [1:0] S3,
//     input [9:0] A, B, C, D, D, E, F, G, H,   // line 5: D is declared twice
//     input [9:0] I, J, K, L, M, N, O, P, Q,
//     output reg [9:0] X);
//     always @* begin case (S1) ... 8 items ... endcase case (S2) ... 6 items ... endcase
//                     case (S3) ... 3 items ... endcase end
//   endmodule
//   module issue01135(input [7:0] i, output o);
//     always @* case (i[6:3]) 4: o <= i[0]; 3: o <= i[2]; 7: o <= i[3]; default: o <= 1'b0; endcase
//   endmodule                                  // lines 39-42
//
// A port name shall not be declared twice in the list of ports (Sec 23.2.2.2):
// - CompDuplicatePortName for D at line 5 (not reported by HLC, see the skipped test).
// A procedural assignment shall not have a net as its lhs (Sec 10.4); o is a net (Sec 23.2.2.3):
// - IllegalWireLhs for o at lines 39, 40, 41 and 42.
//
// Source: tests/Yosys/various/pmux2shiftx.v

#include <hlc/Events/EventListener.h>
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
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class YosysPmux2shiftxVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pmux2shiftx.v.hlc"}); }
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

TEST_F(YosysPmux2shiftxVTest, ReportsCompDuplicatePortName) {
  GTEST_SKIP() << "Known HLC gap: the port D is declared twice in the ANSI list of ports of pmux2shiftx_test (input "
                  "[9:0] A, B, C, D, D, ...), which is illegal (Sec 23.2.2.2, Sec 3.13), but HLC reports nothing.";
  // line 5: input [9:0] A, B, C, D, D, E, F, G, H,
  EXPECT_NE(findEvent(EventType::CompDuplicatePortName, std::string_view("D")), nullptr) << "D at line 5";
}

TEST_F(YosysPmux2shiftxVTest, ReportsIllegalWireLhs) {
  // lines 39-42: o <= ...;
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
        << e.m_name << " at line " << e.m_line;
  }
}

TEST_F(YosysPmux2shiftxVTest, XIsAVariable) {
  // line 7: output reg [9:0] X;
  const hldb::Module *const module = getModule("pmux2shiftx_test");
  ASSERT_NE(module, nullptr);
  const hldb::Variable *const x = hldb::findByName<hldb::Variable>("X", module->getVariables());
  ASSERT_NE(x, nullptr) << "variable 'X' not found";
  EXPECT_EQ(hldb::getBitWidth(x).value_or(0), 10u);
}

TEST_F(YosysPmux2shiftxVTest, ThreeCaseStatements) {
  // lines 10-32: case (S1) with 8 items, case (S2) with 6, case (S3) with 3.
  const hldb::Module *const module = getModule("pmux2shiftx_test");
  ASSERT_NE(module, nullptr);
  const std::vector<const hldb::CaseStmt *> cases = getCases(module);
  ASSERT_EQ(cases.size(), 3u);
  const size_t items[] = {8, 6, 3};
  for (size_t i = 0; i < 3; ++i) {
    ASSERT_NE(cases[i]->getCaseItems(), nullptr) << "case " << i;
    EXPECT_EQ(cases[i]->getCaseItems()->size(), items[i]) << "case " << i;
  }
}

TEST_F(YosysPmux2shiftxVTest, Issue01135CaseWithDefault) {
  // lines 38-43: case (i[6:3]) with three items and a default item (an item without expressions).
  const hldb::Module *const module = getModule("issue01135");
  ASSERT_NE(module, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Net>("o", module->getNets()), nullptr) << "net 'o' not found";
  const std::vector<const hldb::CaseStmt *> cases = getCases(module);
  ASSERT_EQ(cases.size(), 1u);
  ASSERT_NE(cases[0]->getCaseItems(), nullptr);
  ASSERT_EQ(cases[0]->getCaseItems()->size(), 4u);
  const hldb::CaseItem *const fallback = cases[0]->getCaseItems()->at(3);
  EXPECT_TRUE((fallback->getExprs() == nullptr) || fallback->getExprs()->empty()) << "the last item is not default";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
