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

// Tests for tests/YosysTestSuite/various/attrib07_func_call.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: an attribute on a function call, and procedural assignments to a net.
// Checked:
//   - 'out <= ...;' (lines 17 and 18) assigns out, declared 'output wire', and a procedural assignment shall not
//     assign a net (10.4): IllegalWireLhs, at out
//   - do_add (lines 1-7) is a function of the compilation unit (3.12.1), with the inputs inp_a and inp_b
//   - 'do_add (* combinational_adder *) (inp_a, inp_b)' (line 18): the attribute belongs to the call (5.12), which
//     has two arguments and calls do_add
//   - Every port of foo is a net (23.2.2.3)
//
// Source under test (line numbers match the .v file):
//    1  function [7:0] do_add;
//    2    input [7:0] inp_a;
//    3    input [7:0] inp_b;
//    4
//    5    do_add = inp_a + inp_b;
//    6
//    7  endfunction
//    8
//    9  module foo(clk, rst, inp_a, inp_b, out);
//   10    input  wire clk;
//   11    input  wire rst;
//   12    input  wire [7:0] inp_a;
//   13    input  wire [7:0] inp_b;
//   14    output wire [7:0] out;
//   15
//   16    always @(posedge clk)
//   17      if (rst) out <= 0;
//   18      else     out <= do_add (* combinational_adder *) (inp_a, inp_b);
//   19
//   20  endmodule
//   21

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/attribute.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/if_else.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/process_stmt.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

namespace hlc {

class YosysTestSuiteAttrib07FuncCallVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "attrib07_func_call.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  // The procedural assignment of the else branch of the always procedure of foo.
  static const hldb::Assignment *getElseAssignment() {
    const hldb::Module *const module = getModule("foo");
    if ((module == nullptr) || (module->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *module->getProcesses()) {
      if (process->getAnyType() != hldb::AnyType::Always) continue;
      const hldb::EventControl *const control =
          static_cast<const hldb::Always *>(process)->getStmt<hldb::EventControl>();
      if (control == nullptr) return nullptr;
      const hldb::IfElse *const branch = control->getStmt<hldb::IfElse>();
      return (branch == nullptr) ? nullptr : branch->getElseStmt<hldb::Assignment>();
    }
    return nullptr;
  }
};

// 10.4: lines 17-18, 'out <= ...;' -- out is declared 'output wire'.
TEST_F(YosysTestSuiteAttrib07FuncCallVTest, ReportsIllegalWireLhs) {
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 17, 14), nullptr)
      << "10.4: a procedural assignment shall not assign the net out";
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 18, 14), nullptr)
      << "10.4: a procedural assignment shall not assign the net out";
}

// 3.12.1, 13.4: lines 1-7, 'function [7:0] do_add;' declared outside any module.
TEST_F(YosysTestSuiteAttrib07FuncCallVTest, FunctionOfTheCompilationUnit) {
  ASSERT_NE(m_unit, nullptr);
  const hldb::Function *const function = hldb::findByName<hldb::Function>("do_add", m_unit->getTaskFuncs());
  ASSERT_NE(function, nullptr) << "3.12.1: do_add is a function of the compilation unit";
  ASSERT_NE(function->getIODecls(), nullptr);
  ASSERT_EQ(function->getIODecls()->size(), 2u) << "13.4: do_add has two inputs";
  EXPECT_EQ(function->getIODecls()->at(0)->getName(), std::string_view("inp_a")) << "13.4: input 0";
  EXPECT_EQ(function->getIODecls()->at(1)->getName(), std::string_view("inp_b")) << "13.4: input 1";
}

// 5.12: line 18, 'out <= do_add (* combinational_adder *) (inp_a, inp_b);' -- the attribute belongs to the call.
TEST_F(YosysTestSuiteAttrib07FuncCallVTest, AttributeOnTheFunctionCall) {
  const hldb::Assignment *const assignment = getElseAssignment();
  ASSERT_NE(assignment, nullptr) << "else branch 'out <= do_add(...)' not found";
  EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
  const hldb::FuncCall *const call = assignment->getRhs<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "the rhs is a function call";
  EXPECT_EQ(call->getName(), std::string_view("do_add")) << "13.4: the call names do_add";
  EXPECT_NE(hldb::findByName<hldb::Attribute>("combinational_adder", call->getAttributes()), nullptr)
      << "5.12: the attribute combinational_adder belongs to the call";
  ASSERT_NE(call->getArguments(), nullptr);
  EXPECT_EQ(call->getArguments()->size(), 2u) << "13.5: the call has two arguments";
  ASSERT_NE(m_unit, nullptr);
  const hldb::Function *const function = hldb::findByName<hldb::Function>("do_add", m_unit->getTaskFuncs());
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(call->getTaskFunc(), function) << "13.4: the call is to the function do_add of the compilation unit";
}

// 23.2.2.3: lines 10-14, every port is declared wire.
TEST_F(YosysTestSuiteAttrib07FuncCallVTest, PortsAreNets) {
  const hldb::Module *const module = getModule("foo");
  ASSERT_NE(module, nullptr) << "module 'foo' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rst' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: rst is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rst", module->getVariables()), nullptr)
        << "6.5: rst is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inp_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inp_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: inp_a is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inp_a", module->getVariables()), nullptr)
        << "6.5: inp_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inp_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inp_b' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: inp_b is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inp_b", module->getVariables()), nullptr)
        << "6.5: inp_b is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: out is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out", module->getVariables()), nullptr)
        << "6.5: out is a net, not a variable";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
