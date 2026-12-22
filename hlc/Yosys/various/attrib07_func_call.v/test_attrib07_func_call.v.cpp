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

// An attribute on a function call (IEEE 1800-2023 Sec 5.12) and procedural assignments to a net
// (Sec 10.4):
//
//   function [7:0] do_add; input [7:0] inp_a; input [7:0] inp_b; do_add = inp_a + inp_b; endfunction
//   module foo(clk, rst, inp_a, inp_b, out);
//     input wire clk; input wire rst; input wire [7:0] inp_a; input wire [7:0] inp_b;
//     output wire [7:0] out;
//     always @(posedge clk)
//       if (rst) out <= 0;                                                // line 17
//       else     out <= do_add (* combinational_adder *) (inp_a, inp_b);  // line 18
//   endmodule
//
// A procedural assignment shall not have a net as its lhs (Sec 10.4); out is declared wire:
// - IllegalWireLhs for out at lines 17 and 18.
//
// Source: tests/Yosys/various/attrib07_func_call.v

#include <hlc/Events/EventListener.h>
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
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unit.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysAttrib07FuncCallVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "attrib07_func_call.v.hlc"}); }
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

TEST_F(YosysAttrib07FuncCallVTest, ReportsIllegalWireLhs) {
  // lines 17-18: out <= ...;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 17, 14), nullptr) << "out at line 17";
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 18, 14), nullptr) << "out at line 18";
}

TEST_F(YosysAttrib07FuncCallVTest, FunctionOfTheCompilationUnit) {
  // lines 1-7: function [7:0] do_add, declared outside any module.
  ASSERT_NE(m_unit, nullptr);
  const hldb::Function *const function = hldb::findByName<hldb::Function>("do_add", m_unit->getTaskFuncs());
  ASSERT_NE(function, nullptr) << "function 'do_add' not found";
  ASSERT_NE(function->getIODecls(), nullptr);
  ASSERT_EQ(function->getIODecls()->size(), 2u);
  EXPECT_EQ(function->getIODecls()->at(0)->getName(), std::string_view("inp_a"));
  EXPECT_EQ(function->getIODecls()->at(1)->getName(), std::string_view("inp_b"));
}

TEST_F(YosysAttrib07FuncCallVTest, AttributeOnTheFunctionCall) {
  // line 18: do_add (* combinational_adder *) (inp_a, inp_b): the attribute belongs to the call (Sec 5.12).
  const hldb::Assignment *const assignment = getElseAssignment();
  ASSERT_NE(assignment, nullptr) << "else branch 'out <= do_add(...)' not found";
  EXPECT_FALSE(assignment->getBlocking());
  const hldb::FuncCall *const call = assignment->getRhs<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "the rhs is not a function call";
  EXPECT_EQ(call->getName(), std::string_view("do_add"));
  EXPECT_NE(hldb::findByName<hldb::Attribute>("combinational_adder", call->getAttributes()), nullptr)
      << "attribute 'combinational_adder' not on the call";
  ASSERT_NE(call->getArguments(), nullptr);
  EXPECT_EQ(call->getArguments()->size(), 2u);
  ASSERT_NE(m_unit, nullptr);
  const hldb::Function *const function = hldb::findByName<hldb::Function>("do_add", m_unit->getTaskFuncs());
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(call->getTaskFunc(), function);
}

TEST_F(YosysAttrib07FuncCallVTest, PortsAreNets) {
  // lines 10-14: every port is declared wire.
  const hldb::Module *const module = getModule("foo");
  ASSERT_NE(module, nullptr) << "module 'foo' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "clk";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rst' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "rst";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rst", module->getVariables()), nullptr)
        << "rst is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inp_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inp_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "inp_a";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inp_a", module->getVariables()), nullptr)
        << "inp_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inp_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inp_b' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "inp_b";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inp_b", module->getVariables()), nullptr)
        << "inp_b is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "out";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out", module->getVariables()), nullptr)
        << "out is a net, not a variable";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
