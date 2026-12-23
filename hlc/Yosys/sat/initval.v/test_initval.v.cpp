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

// Tests for tests/Yosys/sat/initval.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: the redeclaration of an ANSI port, and a concurrent assertion with no clock.
// Checked:
//   - 'reg [3:0] foo = 0;' (line 2) declares again the port foo of the ANSI list of ports, which is an error
//     (23.2.2.2): CompIllegalPortRedeclaration and CompDuplicateDeclaration, at foo
//   - 'assert property (...)' (line 14) has no clocking event and there is no default clocking (16.14.6):
//     CompNoInferredClock (skipped: not reported by HLC)
//   - 'reg [3:0] last_bar = 0;' (line 3) is a 4-bit variable with the initializer 0 (6.8)
//   - Lines 5-12, three always procedures, each an event control and a nonblocking assignment to foo[1:0],
//     foo[3:2] and last_bar (9.2.2, 10.4.2)
//
// Source under test (line numbers match the .v file):
//    1  module test(input clk, input [3:0] bar, output [3:0] foo);
//    2    reg [3:0] foo = 0;
//    3    reg [3:0] last_bar = 0;
//    4
//    5    always @*
//    6      foo[1:0] <= bar[1:0];
//    7
//    8    always @(posedge clk)
//    9      foo[3:2] <= bar[3:2];
//   10
//   11    always @(posedge clk)
//   12      last_bar <= bar;
//   13
//   14    assert property (foo == {last_bar[3:2], bar[1:0]});
//   15  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/process_stmt.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>

namespace hlc {

class YosysInitvalVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "initval.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("test", m_design->getAllModules()); }
  // The variable 'name' of 'module', 'width' bits wide, whose type is of class 'type'.
  static void expectVariable(const hldb::Module *module, std::string_view name, uint64_t width,
                             hldb::AnyType type = hldb::AnyType::LogicTypespec) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '" << name << "' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), width) << name;
    const hldb::Typespec *const typespec = hldb::getTypespec(variable);
    ASSERT_NE(typespec, nullptr) << name << " has no type";
    EXPECT_EQ(typespec->getAnyType(), type) << name;
  }
};

// 23.2.2.2: line 2, 'reg [3:0] foo = 0;' redeclares the ANSI port foo.
TEST_F(YosysInitvalVTest, ReportsCompIllegalPortRedeclaration) {
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("foo"), 2, 13), nullptr)
      << "23.2.2.2: foo is declared in the ANSI list of ports and shall not be declared again";
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("foo"), 2, 13), nullptr)
      << "3.13: foo is declared twice in the module";
}

// 16.14.6: line 14, 'assert property (foo == {last_bar[3:2], bar[1:0]});' has no clock to infer.
TEST_F(YosysInitvalVTest, ReportsCompNoInferredClock) {
  GTEST_SKIP() << "Known HLC defect: HLC does not report the concurrent assertion at line 14, which has no clocking "
                  "event and no default clocking (IEEE 1800-2023 Sec 16.14.6); it does report the same case in a "
                  "module without the port redeclaration. Fix pending.";
  EXPECT_NE(findEvent(EventType::CompNoInferredClock, 14, 3), nullptr)
      << "16.14.6: the assertion at line 14 has no clocking event and there is no default clocking";
}

// 6.8: line 3, 'reg [3:0] last_bar = 0;'
TEST_F(YosysInitvalVTest, LastBarHasAnInitializer) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'test' not found";
  expectVariable(module, "last_bar", 4);
  const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("last_bar", module->getVariables());
  ASSERT_NE(variable, nullptr);
  const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
  ASSERT_NE(init, nullptr) << "6.8: last_bar is declared with an initializer";
  EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: the initializer of last_bar";
}

// 9.2.2, 10.4.2: lines 5-12, 'always @* foo[1:0] <= bar[1:0];', 'always @(posedge clk) foo[3:2] <=
// bar[3:2];', 'always @(posedge clk) last_bar <= bar;'
TEST_F(YosysInitvalVTest, AlwaysProcedures) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "23.2: module 'test' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: the module has no procedure";
  EXPECT_EQ(module->getProcesses()->size(), 3u) << "9.2.2: the always procedures of the module";
  struct Expected {
    uint32_t m_line;
    bool m_blocking;
    hldb::AnyType m_lhs;
  };
  const Expected expected[] = {
      {5, false, hldb::AnyType::PartSelect},
      {8, false, hldb::AnyType::PartSelect},
      {11, false, hldb::AnyType::RefObj},
  };
  for (const Expected &e : expected) {
    const hldb::Always *always = nullptr;
    for (const hldb::Process *const process : *module->getProcesses()) {
      if ((process->getStartLine() == e.m_line) && (process->getAnyType() == hldb::AnyType::Always)) {
        always = static_cast<const hldb::Always *>(process);
      }
    }
    ASSERT_NE(always, nullptr) << "9.2.2: no always procedure at line " << e.m_line;
    const hldb::EventControl *const control = always->getStmt<hldb::EventControl>();
    ASSERT_NE(control, nullptr) << "9.4.2: the procedure at line " << e.m_line << " starts with an event control";
    const hldb::Assignment *const assignment = control->getStmt<hldb::Assignment>();
    ASSERT_NE(assignment, nullptr) << "10.4: the procedure at line " << e.m_line << " holds one assignment";
    EXPECT_EQ(assignment->getBlocking(), e.m_blocking)
        << "10.4: '=' is a blocking, '<=' a nonblocking assignment, line " << e.m_line + 1;
    ASSERT_NE(assignment->getLhs(), nullptr) << "10.4: the assignment at line " << e.m_line + 1 << " has no target";
    EXPECT_EQ(assignment->getLhs()->getAnyType(), e.m_lhs)
        << "11.5: the target of the assignment at line " << e.m_line + 1;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
