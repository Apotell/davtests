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

// Tests for tests/YosysTests/frontends/read_verilog_real_value_shift_concat
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: multiplexers, a top, concatenation, replication and shift operators, and a testbench.
// Source under test: tests/YosysTests/frontends/common.v (47 lines),
// tests/YosysTests/frontends/read_verilog_real_value_shift_concat/top.v (219 lines),
// tests/YosysTests/frontends/read_verilog_real_value_shift_concat/testbench.v (43 lines); the lines checked
// are quoted with each test.
// (top1.v in the same directory is not read by any run of the original flow; it is not compiled.)
// Checked:
//   - 23.2.2.1, 6.7, 6.8: the ports and declarations of mux2, mux4, mux8 and mux16
//   - 9.4.2.2, 11.4.11: mux2, 'always @(*) Y = (S)? B : A;' with the operands in order
//   - 12.5, 11.5.1: mux4 and mux8, an always @* block holding a case statement whose item i assigns D[i] to Y
//   - 10.3.2, 11.5.1: mux16, 'assign Y = D[S];'
//   - 23.2.2.2, 23.3.2.2: the ports of top and its instances u_mux2, u_mux4, u_mux8, u_mux16, connected by name to
//     bit- and part-selects of S and D
//   - 6.7, 6.8: the declarations and initializers of testbench
//   - 23.3.2.2: uut connects top by name; m2_test, m4_test, m8_test, m16_test are instances of assert_tri
//   - 9.4.2, 10.4.2, 11.4.12, 11.4.3: 'always @(posedge clk) begin D <= {D[14:0],D[15]}; S <= S + 1; end'
//   - 6.7, 6.8, 6.12.1: 'reg b,c = 1.01; wire a;' in top, the real initializer of c
//   - 6.7, 6.8, 6.11.3: the declarations, initializers and signing of concatenation_operator
//   - 10.3.2, 11.4.12: its three continuous assignments of concatenations, operands in order
//   - 9.4.1, 11.4.7: 'always #1 r_CLOCK = !r_CLOCK;'
//   - 9.4.2, 10.4.2, 11.5.1: the shift register 'r_SHIFT_REG[7:0] <= {r_SHIFT_REG[6:0], r_SHIFT_REG[7]}'
//   - 6.20.2, 27.5, 11.4.12.1: the parameters of replication_operator and its if-else generate construct
//   - 23.2.2.1, 6.20.2, 11.4.10: Shift and SShift, their ports, parameter B and the shifts <<, >>, <<<, >>>
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_comb take inputs and hold one always
//     procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsReadVerilogRealValueShiftConcatTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "read_verilog_real_value_shift_concat.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  // The connection of instance 'instance' to the port named 'formal' (a connection by name).
  static const hldb::NamedArgument *getArgument(const hldb::RefInstance *instance, std::string_view formal) {
    if (instance->getArguments() == nullptr) return nullptr;
    for (const hldb::NamedArgument *const argument : *instance->getArguments()) {
      const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
      if ((low != nullptr) && (low->getName() == formal)) return argument;
    }
    return nullptr;
  }
};

// 23.2.2.1: top.v lines 1-4, 'module mux2 (S,A,B,Y); input S; input A,B; output reg Y;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux2Ports) {
  const hldb::Module *const module = getModule("mux2");
  ASSERT_NE(module, nullptr) << "module 'mux2' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"S", vpiInput},
      {"A", vpiInput},
      {"B", vpiInput},
      {"Y", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.10, 23.2.2.1: top.v lines 2-4 -- the inputs are nets, 'output reg Y' a variable.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux2Declarations) {
  const hldb::Module *const module = getModule("mux2");
  ASSERT_NE(module, nullptr) << "module 'mux2' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("S", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'S' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: S is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("S", module->getVariables()), nullptr)
        << "6.5: S is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("A", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'A' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: A is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("A", module->getVariables()), nullptr)
        << "6.5: A is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("B", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'B' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: B is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("B", module->getVariables()), nullptr)
        << "6.5: B is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("Y", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'Y' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: Y is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("Y", module->getNets()), nullptr) << "6.5: Y is a variable, not a net";
  }
}

// 9.4.2.2, 10.4.1, 11.4.11: top.v lines 7-8, 'always @(*) Y = (S)? B : A;' (BUG is not defined, so the
// `else branch of lines 11-12 is not compiled)
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux2Body) {
  const hldb::Module *const module = getModule("mux2");
  ASSERT_NE(module, nullptr) << "23.2: module 'mux2' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: mux2 has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: mux2 has one always procedure";
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure starts with an event control";
  EXPECT_TRUE(control->getIsImplicitControl()) << "9.4.2.2: '@(*)' is an implicit event expression";
  const hldb::Assignment *const assignment = control->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr) << "10.4.1: the controlled statement is an assignment";
  EXPECT_TRUE(assignment->getBlocking()) << "10.4.1: '=' is a blocking assignment";
  const hldb::Variable *const y = hldb::findByName<hldb::Variable>("Y", module->getVariables());
  ASSERT_NE(y, nullptr) << "23.2.2.1: 'output reg Y' is a variable";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), y) << "10.4.1: the assignment writes Y";
  const hldb::Operation *const choice = assignment->getRhs<hldb::Operation>();
  ASSERT_NE(choice, nullptr) << "11.4.11: the value is an operation";
  EXPECT_EQ(choice->getOpType(), vpiConditionOp) << "11.4.11: '(S)? B : A' is a conditional operator";
  ASSERT_NE(choice->getOperands(), nullptr) << "11.4.11: the conditional operator has no operand";
  ASSERT_EQ(choice->getOperands()->size(), 3u) << "11.4.11: condition, then value, else value";
  const std::string_view names[] = {"S", "B", "A"};
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Net *const expected = hldb::findByName<hldb::Net>(names[i], module->getNets());
    ASSERT_NE(expected, nullptr) << "23.2.2.1: the input " << names[i] << " is a net";
    EXPECT_EQ(hldb::getActual<hldb::Net>(choice->getOperands()->at(i)), expected)
        << "11.4.11: operand " << i << " of '(S)? B : A' is " << names[i];
  }
}

// 23.2.2.1: top.v lines 16-20, 'module mux4 ( S, D, Y ); input[1:0] S; input[3:0] D; output Y;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux4Ports) {
  const hldb::Module *const module = getModule("mux4");
  ASSERT_NE(module, nullptr) << "module 'mux4' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"S", vpiInput},
      {"D", vpiInput},
      {"Y", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8, 23.2.2.1: top.v lines 18-24 -- 'wire[1:0] S;', 'wire[3:0] D;' complete the ports as
// nets, 'reg Y;' completes Y as a variable.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux4Declarations) {
  const hldb::Module *const module = getModule("mux4");
  ASSERT_NE(module, nullptr) << "module 'mux4' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("S", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'S' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: S is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("S", module->getVariables()), nullptr)
        << "6.5: S is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("D", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'D' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: D is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("D", module->getVariables()), nullptr)
        << "6.5: D is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("Y", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'Y' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: Y is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("Y", module->getNets()), nullptr) << "6.5: Y is a variable, not a net";
  }
}

// 9.4.2.2, 12.5, 10.4.1, 11.5.1: top.v lines 26-38, 'always @* begin case( S ) 0 : Y = D[0]; 1 : Y = D[1]; ...
// 3 : Y = D[3]; endcase end' (BUG is not defined, so each item i assigns D[i])
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux4Body) {
  const hldb::Module *const module = getModule("mux4");
  ASSERT_NE(module, nullptr) << "23.2: module 'mux4' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: mux4 has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: mux4 has one always procedure";
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure starts with an event control";
  EXPECT_TRUE(control->getIsImplicitControl()) << "9.4.2.2: '@*' is an implicit event expression";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the controlled statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 1u) << "9.3.1: the block holds one case statement";
  const hldb::CaseStmt *const choice = any_cast<hldb::CaseStmt>(block->getStmts()->at(0));
  ASSERT_NE(choice, nullptr) << "12.5: 'case( S )' is a case statement";
  EXPECT_EQ(choice->getCaseType(), vpiCaseExact) << "12.5: the statement is written 'case'";
  const hldb::Net *const s = hldb::findByName<hldb::Net>("S", module->getNets());
  ASSERT_NE(s, nullptr) << "23.2.2.1: the net S is not declared";
  EXPECT_EQ(hldb::getActual<hldb::Net>(choice->getCondition()), s) << "12.5: the case expression is S";
  const hldb::Net *const d = hldb::findByName<hldb::Net>("D", module->getNets());
  ASSERT_NE(d, nullptr) << "23.2.2.1: the net D is not declared";
  const hldb::Variable *const y = hldb::findByName<hldb::Variable>("Y", module->getVariables());
  ASSERT_NE(y, nullptr) << "6.8: 'reg Y;' is a variable";
  ASSERT_NE(choice->getCaseItems(), nullptr) << "12.5: the case statement has no item";
  ASSERT_EQ(choice->getCaseItems()->size(), 4u) << "12.5: 4 case items and no default";
  for (size_t i = 0; i < 4u; ++i) {
    const std::string text = std::to_string(i);
    const hldb::CaseItem *const item = choice->getCaseItems()->at(i);
    ASSERT_NE(item->getExprs(), nullptr) << "12.5: item " << i << " has no expression";
    ASSERT_EQ(item->getExprs()->size(), 1u) << "12.5: item " << i << " has one expression";
    const hldb::Constant *const label = any_cast<hldb::Constant>(item->getExprs()->at(0));
    ASSERT_NE(label, nullptr) << "12.5: the expression of item " << i << " is a constant";
    EXPECT_EQ(label->getDecompile(), std::string_view(text)) << "12.5: item " << i << " is labeled " << i;
    const hldb::Assignment *const assignment = item->getStmt<hldb::Assignment>();
    ASSERT_NE(assignment, nullptr) << "10.4.1: the statement of item " << i << " is an assignment";
    EXPECT_TRUE(assignment->getBlocking()) << "10.4.1: item " << i << " uses a blocking assignment";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), y) << "10.4.1: item " << i << " writes Y";
    const hldb::BitSelect *const select = assignment->getRhs<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "11.5.1: item " << i << " assigns a bit-select";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), d) << "11.5.1: item " << i << " selects D";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of D[" << i << "] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view(text)) << "11.5.1: item " << i << " assigns D[" << i << "]";
  }
}

// 23.2.2.1: top.v lines 42-46, 'module mux8 ( S, D, Y ); input[2:0] S; input[7:0] D;
// output Y;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux8Ports) {
  const hldb::Module *const module = getModule("mux8");
  ASSERT_NE(module, nullptr) << "module 'mux8' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"S", vpiInput},
      {"D", vpiInput},
      {"Y", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8, 23.2.2.1: top.v lines 44-50 -- 'wire[2:0] S;', 'wire[7:0] D;' complete the ports as
// nets, 'reg Y;' completes Y as a variable.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux8Declarations) {
  const hldb::Module *const module = getModule("mux8");
  ASSERT_NE(module, nullptr) << "module 'mux8' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("S", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'S' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 3u) << "6.9.1: S is 3 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("S", module->getVariables()), nullptr)
        << "6.5: S is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("D", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'D' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: D is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("D", module->getVariables()), nullptr)
        << "6.5: D is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("Y", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'Y' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: Y is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("Y", module->getNets()), nullptr) << "6.5: Y is a variable, not a net";
  }
}

// 9.4.2.2, 12.5, 10.4.1, 11.5.1: top.v lines 52-68, 'always @* begin case( S ) 0 : Y = D[0]; 1 : Y = D[1]; ...
// 7 : Y = D[7]; endcase end' (BUG is not defined, so each item i assigns D[i])
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux8Body) {
  const hldb::Module *const module = getModule("mux8");
  ASSERT_NE(module, nullptr) << "23.2: module 'mux8' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: mux8 has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: mux8 has one always procedure";
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure starts with an event control";
  EXPECT_TRUE(control->getIsImplicitControl()) << "9.4.2.2: '@*' is an implicit event expression";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the controlled statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 1u) << "9.3.1: the block holds one case statement";
  const hldb::CaseStmt *const choice = any_cast<hldb::CaseStmt>(block->getStmts()->at(0));
  ASSERT_NE(choice, nullptr) << "12.5: 'case( S )' is a case statement";
  EXPECT_EQ(choice->getCaseType(), vpiCaseExact) << "12.5: the statement is written 'case'";
  const hldb::Net *const s = hldb::findByName<hldb::Net>("S", module->getNets());
  ASSERT_NE(s, nullptr) << "23.2.2.1: the net S is not declared";
  EXPECT_EQ(hldb::getActual<hldb::Net>(choice->getCondition()), s) << "12.5: the case expression is S";
  const hldb::Net *const d = hldb::findByName<hldb::Net>("D", module->getNets());
  ASSERT_NE(d, nullptr) << "23.2.2.1: the net D is not declared";
  const hldb::Variable *const y = hldb::findByName<hldb::Variable>("Y", module->getVariables());
  ASSERT_NE(y, nullptr) << "6.8: 'reg Y;' is a variable";
  ASSERT_NE(choice->getCaseItems(), nullptr) << "12.5: the case statement has no item";
  ASSERT_EQ(choice->getCaseItems()->size(), 8u) << "12.5: 8 case items and no default";
  for (size_t i = 0; i < 8u; ++i) {
    const std::string text = std::to_string(i);
    const hldb::CaseItem *const item = choice->getCaseItems()->at(i);
    ASSERT_NE(item->getExprs(), nullptr) << "12.5: item " << i << " has no expression";
    ASSERT_EQ(item->getExprs()->size(), 1u) << "12.5: item " << i << " has one expression";
    const hldb::Constant *const label = any_cast<hldb::Constant>(item->getExprs()->at(0));
    ASSERT_NE(label, nullptr) << "12.5: the expression of item " << i << " is a constant";
    EXPECT_EQ(label->getDecompile(), std::string_view(text)) << "12.5: item " << i << " is labeled " << i;
    const hldb::Assignment *const assignment = item->getStmt<hldb::Assignment>();
    ASSERT_NE(assignment, nullptr) << "10.4.1: the statement of item " << i << " is an assignment";
    EXPECT_TRUE(assignment->getBlocking()) << "10.4.1: item " << i << " uses a blocking assignment";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), y) << "10.4.1: item " << i << " writes Y";
    const hldb::BitSelect *const select = assignment->getRhs<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "11.5.1: item " << i << " assigns a bit-select";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), d) << "11.5.1: item " << i << " selects D";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of D[" << i << "] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view(text)) << "11.5.1: item " << i << " assigns D[" << i << "]";
  }
}

// 23.2.2.1: top.v lines 72-75, 'module mux16 (D, S, Y); input [15:0] D; input [3:0] S; output Y;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux16Ports) {
  const hldb::Module *const module = getModule("mux16");
  ASSERT_NE(module, nullptr) << "module 'mux16' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"D", vpiInput},
      {"S", vpiInput},
      {"Y", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.10, 23.2.2.1: top.v lines 73-75 -- ports declared without a data type are nets.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux16Declarations) {
  const hldb::Module *const module = getModule("mux16");
  ASSERT_NE(module, nullptr) << "module 'mux16' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("D", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'D' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 16u) << "6.9.1: D is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("D", module->getVariables()), nullptr)
        << "6.5: D is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("S", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'S' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: S is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("S", module->getVariables()), nullptr)
        << "6.5: S is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("Y", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'Y' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: Y is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("Y", module->getVariables()), nullptr)
        << "6.5: Y is a net, not a variable";
  }
}

// 10.3.2, 11.5.1: top.v line 77, 'assign Y = D[S];' -- a bit-select with a variable index
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, Mux16ContinuousAssignment) {
  const hldb::Module *const module = getModule("mux16");
  ASSERT_NE(module, nullptr) << "23.2: module 'mux16' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: mux16 has no continuous assignment";
  ASSERT_EQ(module->getContAssigns()->size(), 1u) << "10.3.2: mux16 has one continuous assignment";
  const hldb::ContAssign *const assign = module->getContAssigns()->at(0);
  const hldb::Net *const y = hldb::findByName<hldb::Net>("Y", module->getNets());
  ASSERT_NE(y, nullptr) << "23.2.2.1: the output Y is a net";
  EXPECT_EQ(hldb::getActual<hldb::Net>(assign->getLhs()), y) << "10.3.2: the assignment drives Y";
  const hldb::BitSelect *const select = assign->getRhs<hldb::BitSelect>();
  ASSERT_NE(select, nullptr) << "11.5.1: 'D[S]' is a bit-select";
  const hldb::Net *const d = hldb::findByName<hldb::Net>("D", module->getNets());
  ASSERT_NE(d, nullptr) << "23.2.2.1: the input D is a net";
  const hldb::Net *const s = hldb::findByName<hldb::Net>("S", module->getNets());
  ASSERT_NE(s, nullptr) << "23.2.2.1: the input S is a net";
  EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), d) << "11.5.1: the bit-select selects D";
  EXPECT_EQ(hldb::getActual<hldb::Net>(select->getIndex()), s) << "11.5.1: the index of the bit-select is S";
}

// 23.2.2.2: top.v lines 82-86, 'module top ( input [3:0] S, input [15:0] D, output M2,M4,M8,M16 );'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"S", vpiInput}, {"D", vpiInput}, {"M2", vpiOutput}, {"M4", vpiOutput}, {"M8", vpiOutput}, {"M16", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 6u) << "23.2.2: 6 ports";
  for (size_t i = 0; i < 6u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.10, 23.2.2.2: top.v lines 83-85 -- ports declared without a data type are nets.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("S", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'S' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: S is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("S", module->getVariables()), nullptr)
        << "6.5: S is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("D", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'D' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 16u) << "6.9.1: D is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("D", module->getVariables()), nullptr)
        << "6.5: D is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("M2", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'M2' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: M2 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("M2", module->getVariables()), nullptr)
        << "6.5: M2 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("M4", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'M4' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: M4 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("M4", module->getVariables()), nullptr)
        << "6.5: M4 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("M8", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'M8' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: M8 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("M8", module->getVariables()), nullptr)
        << "6.5: M8 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("M16", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'M16' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: M16 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("M16", module->getVariables()), nullptr)
        << "6.5: M16 is a net, not a variable";
  }
}

// 23.3.2.2: top.v lines 88-93, 'mux2 u_mux2 ( .S (S[0]), .A (D[0]), .B (D[1]), .Y (M2) );'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TopMux2) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_mux2", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_mux2' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_mux2' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("mux2")) << "23.3.2: u_mux2 is an instance of mux2";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module mux2 is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_mux2 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2.2: 4 connections by name";
  {
    // .S(S[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "S");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .S is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .S is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .S connects a bit-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("S", module->getNets());
    ASSERT_NE(expected, nullptr) << "'S' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected) << "11.5.1: the bit-select selects S";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of S[0] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("0")) << "11.5.1: S[0]";
  }
  {
    // .A(D[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .A connects a bit-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("D", module->getNets());
    ASSERT_NE(expected, nullptr) << "'D' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected) << "11.5.1: the bit-select selects D";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of D[0] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("0")) << "11.5.1: D[0]";
  }
  {
    // .B(D[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .B is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .B connects a bit-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("D", module->getNets());
    ASSERT_NE(expected, nullptr) << "'D' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected) << "11.5.1: the bit-select selects D";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of D[1] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("1")) << "11.5.1: D[1]";
  }
  {
    // .Y(M2)
    const hldb::NamedArgument *const argument = getArgument(instance, "Y");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .Y is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .Y is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M2", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M2' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .Y connects the net M2";
  }
}

// 23.3.2.2: top.v lines 96-100, 'mux4 u_mux4 ( .S (S[1:0]), .D (D[3:0]), .Y (M4) );'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TopMux4) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_mux4", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_mux4' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_mux4' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("mux4")) << "23.3.2: u_mux4 is an instance of mux4";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module mux4 is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_mux4 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
  {
    // .S(S[1:0])
    const hldb::NamedArgument *const argument = getArgument(instance, "S");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .S is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .S is a connection by name";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .S connects a part-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("S", module->getNets());
    ASSERT_NE(expected, nullptr) << "'S' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected) << "11.5.1: the part-select selects S";
    ASSERT_NE(select->getRange(), nullptr) << "11.5.1: S[1:0] has a range";
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "11.5.1: the left bound of S[1:0] is a constant";
    ASSERT_NE(right, nullptr) << "11.5.1: the right bound of S[1:0] is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("1")) << "11.5.1: S[1:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "11.5.1: S[1:0]";
  }
  {
    // .D(D[3:0])
    const hldb::NamedArgument *const argument = getArgument(instance, "D");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .D is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .D is a connection by name";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .D connects a part-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("D", module->getNets());
    ASSERT_NE(expected, nullptr) << "'D' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected) << "11.5.1: the part-select selects D";
    ASSERT_NE(select->getRange(), nullptr) << "11.5.1: D[3:0] has a range";
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "11.5.1: the left bound of D[3:0] is a constant";
    ASSERT_NE(right, nullptr) << "11.5.1: the right bound of D[3:0] is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("3")) << "11.5.1: D[3:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "11.5.1: D[3:0]";
  }
  {
    // .Y(M4)
    const hldb::NamedArgument *const argument = getArgument(instance, "Y");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .Y is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .Y is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M4", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M4' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .Y connects the net M4";
  }
}

// 23.3.2.2: top.v lines 102-106, 'mux8 u_mux8 ( .S (S[2:0]), .D (D[7:0]), .Y (M8) );'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TopMux8) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_mux8", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_mux8' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_mux8' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("mux8")) << "23.3.2: u_mux8 is an instance of mux8";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module mux8 is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_mux8 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
  {
    // .S(S[2:0])
    const hldb::NamedArgument *const argument = getArgument(instance, "S");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .S is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .S is a connection by name";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .S connects a part-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("S", module->getNets());
    ASSERT_NE(expected, nullptr) << "'S' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected) << "11.5.1: the part-select selects S";
    ASSERT_NE(select->getRange(), nullptr) << "11.5.1: S[2:0] has a range";
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "11.5.1: the left bound of S[2:0] is a constant";
    ASSERT_NE(right, nullptr) << "11.5.1: the right bound of S[2:0] is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("2")) << "11.5.1: S[2:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "11.5.1: S[2:0]";
  }
  {
    // .D(D[7:0])
    const hldb::NamedArgument *const argument = getArgument(instance, "D");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .D is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .D is a connection by name";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .D connects a part-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("D", module->getNets());
    ASSERT_NE(expected, nullptr) << "'D' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected) << "11.5.1: the part-select selects D";
    ASSERT_NE(select->getRange(), nullptr) << "11.5.1: D[7:0] has a range";
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "11.5.1: the left bound of D[7:0] is a constant";
    ASSERT_NE(right, nullptr) << "11.5.1: the right bound of D[7:0] is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("7")) << "11.5.1: D[7:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "11.5.1: D[7:0]";
  }
  {
    // .Y(M8)
    const hldb::NamedArgument *const argument = getArgument(instance, "Y");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .Y is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .Y is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M8", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M8' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .Y connects the net M8";
  }
}

// 23.3.2.2: top.v lines 108-112, 'mux16 u_mux16 ( .S (S[3:0]), .D (D[15:0]), .Y (M16) );'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TopMux16) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_mux16", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_mux16' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_mux16' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("mux16")) << "23.3.2: u_mux16 is an instance of mux16";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module mux16 is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_mux16 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
  {
    // .S(S[3:0])
    const hldb::NamedArgument *const argument = getArgument(instance, "S");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .S is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .S is a connection by name";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .S connects a part-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("S", module->getNets());
    ASSERT_NE(expected, nullptr) << "'S' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected) << "11.5.1: the part-select selects S";
    ASSERT_NE(select->getRange(), nullptr) << "11.5.1: S[3:0] has a range";
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "11.5.1: the left bound of S[3:0] is a constant";
    ASSERT_NE(right, nullptr) << "11.5.1: the right bound of S[3:0] is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("3")) << "11.5.1: S[3:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "11.5.1: S[3:0]";
  }
  {
    // .D(D[15:0])
    const hldb::NamedArgument *const argument = getArgument(instance, "D");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .D is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .D is a connection by name";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .D connects a part-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("D", module->getNets());
    ASSERT_NE(expected, nullptr) << "'D' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected) << "11.5.1: the part-select selects D";
    ASSERT_NE(select->getRange(), nullptr) << "11.5.1: D[15:0] has a range";
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "11.5.1: the left bound of D[15:0] is a constant";
    ASSERT_NE(right, nullptr) << "11.5.1: the right bound of D[15:0] is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("15")) << "11.5.1: D[15:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "11.5.1: D[15:0]";
  }
  {
    // .Y(M16)
    const hldb::NamedArgument *const argument = getArgument(instance, "Y");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .Y is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .Y is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M16", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M16' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .Y connects the net M16";
  }
}

// 6.7, 6.8: top.v lines 114-115, 'reg b,c = 1.01;', 'wire a;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TopExtraDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: a is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("a", module->getVariables()), nullptr)
        << "6.5: a is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'b' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: b is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("b", module->getNets()), nullptr) << "6.5: b is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("c", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'c' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: c is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("c", module->getNets()), nullptr) << "6.5: c is a variable, not a net";
  }
}

// 6.8, 6.12.1: top.v line 114, 'reg b,c = 1.01;' -- the initializer belongs to c only; it is a real
// literal, converted to the 1-bit type of c when assigned.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TopRealInitializer) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("c", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'c' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: c has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1.01")) << "6.8: c is initialized to 1.01";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'b' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: b is declared without an initializer";
  }
}

// 6.7, 6.8: top.v lines 121-131, the regs r_VAL_1 .. r_SHIFT_REG and the wires w_CAT, w_CAT_2, w_CAT_3
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ConcatenationDeclarations) {
  const hldb::Module *const module = getModule("concatenation_operator");
  ASSERT_NE(module, nullptr) << "module 'concatenation_operator' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("w_CAT", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'w_CAT' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: w_CAT is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("w_CAT", module->getVariables()), nullptr)
        << "6.5: w_CAT is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("w_CAT_2", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'w_CAT_2' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: w_CAT_2 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("w_CAT_2", module->getVariables()), nullptr)
        << "6.5: w_CAT_2 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("w_CAT_3", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'w_CAT_3' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 16u) << "6.9.1: w_CAT_3 is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("w_CAT_3", module->getVariables()), nullptr)
        << "6.5: w_CAT_3 is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_VAL_1", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'r_VAL_1' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: r_VAL_1 is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("r_VAL_1", module->getNets()), nullptr)
        << "6.5: r_VAL_1 is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_VAL_2", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'r_VAL_2' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: r_VAL_2 is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("r_VAL_2", module->getNets()), nullptr)
        << "6.5: r_VAL_2 is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_UNSIGNED", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'r_UNSIGNED' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: r_UNSIGNED is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("r_UNSIGNED", module->getNets()), nullptr)
        << "6.5: r_UNSIGNED is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_SIGNED", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'r_SIGNED' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: r_SIGNED is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("r_SIGNED", module->getNets()), nullptr)
        << "6.5: r_SIGNED is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_CLOCK", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'r_CLOCK' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: r_CLOCK is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("r_CLOCK", module->getNets()), nullptr)
        << "6.5: r_CLOCK is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_SHIFT_REG", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'r_SHIFT_REG' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: r_SHIFT_REG is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("r_SHIFT_REG", module->getNets()), nullptr)
        << "6.5: r_SHIFT_REG is a variable, not a net";
  }
}

// 6.8: top.v lines 121-131, each reg of concatenation_operator has an initializer.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ConcatenationInitializers) {
  const hldb::Module *const module = getModule("concatenation_operator");
  ASSERT_NE(module, nullptr) << "23.2: module 'concatenation_operator' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_VAL_1", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'r_VAL_1' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: r_VAL_1 has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("4'b0111")) << "6.8: r_VAL_1 is initialized to 4'b0111";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_VAL_2", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'r_VAL_2' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: r_VAL_2 has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("4'b1100")) << "6.8: r_VAL_2 is initialized to 4'b1100";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_UNSIGNED", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'r_UNSIGNED' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: r_UNSIGNED has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("4'b0010")) << "6.8: r_UNSIGNED is initialized to 4'b0010";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_SIGNED", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'r_SIGNED' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: r_SIGNED has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("4'b1110")) << "6.8: r_SIGNED is initialized to 4'b1110";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_CLOCK", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'r_CLOCK' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: r_CLOCK has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1'b0")) << "6.8: r_CLOCK is initialized to 1'b0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_SHIFT_REG", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'r_SHIFT_REG' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: r_SHIFT_REG has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("8'h01")) << "6.8: r_SHIFT_REG is initialized to 8'h01";
  }
}

// 6.8, 6.11.3: top.v lines 125-126, 'reg [3:0] r_UNSIGNED = 4'b0010;', 'reg signed [3:0] r_SIGNED = 4'b1110;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ConcatenationSigning) {
  const hldb::Module *const module = getModule("concatenation_operator");
  ASSERT_NE(module, nullptr) << "23.2: module 'concatenation_operator' not found";
  const hldb::Variable *const signedReg = hldb::findByName<hldb::Variable>("r_SIGNED", module->getVariables());
  ASSERT_NE(signedReg, nullptr) << "6.8: the variable r_SIGNED is not declared";
  const hldb::Typespec *const signedType = hldb::getTypespec(signedReg);
  ASSERT_NE(signedType, nullptr) << "6.8: r_SIGNED has no type";
  EXPECT_TRUE(hldb::getSigned(signedType)) << "6.11.3: r_SIGNED is declared signed";
  const hldb::Variable *const unsignedReg = hldb::findByName<hldb::Variable>("r_UNSIGNED", module->getVariables());
  ASSERT_NE(unsignedReg, nullptr) << "6.8: the variable r_UNSIGNED is not declared";
  const hldb::Typespec *const unsignedType = hldb::getTypespec(unsignedReg);
  ASSERT_NE(unsignedType, nullptr) << "6.8: r_UNSIGNED has no type";
  EXPECT_FALSE(hldb::getSigned(unsignedType)) << "6.11.3: a reg is unsigned unless declared signed";
}

// 10.3.2, 11.4.12: top.v lines 134, 137 and 140, three continuous assignments of concatenations
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ConcatenationContinuousAssignments) {
  const hldb::Module *const module = getModule("concatenation_operator");
  ASSERT_NE(module, nullptr) << "23.2: module 'concatenation_operator' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: concatenation_operator has no continuous assignment";
  ASSERT_EQ(module->getContAssigns()->size(), 3u) << "10.3.2: concatenation_operator has three continuous assignments";
  {
    // line 134, 'assign w_CAT = {r_VAL_1, r_VAL_2};'
    const hldb::Net *const target = hldb::findByName<hldb::Net>("w_CAT", module->getNets());
    ASSERT_NE(target, nullptr) << "6.7: the net w_CAT is not declared";
    const hldb::ContAssign *found = nullptr;
    for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
      if (hldb::getActual<hldb::Net>(assign->getLhs()) == target) found = assign;
    }
    ASSERT_NE(found, nullptr) << "10.3.2: no continuous assignment drives w_CAT";
    const hldb::Operation *const concat = found->getRhs<hldb::Operation>();
    ASSERT_NE(concat, nullptr) << "11.4.12: the value of w_CAT is an operation";
    EXPECT_EQ(concat->getOpType(), vpiConcatOp) << "11.4.12: '{r_VAL_1, r_VAL_2}' is a concatenation";
    ASSERT_NE(concat->getOperands(), nullptr) << "11.4.12: the concatenation has no operand";
    ASSERT_EQ(concat->getOperands()->size(), 2u) << "11.4.12: the concatenation has two operands";
    const std::string_view names[] = {"r_VAL_1", "r_VAL_2"};
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Variable *const expected = hldb::findByName<hldb::Variable>(names[i], module->getVariables());
      ASSERT_NE(expected, nullptr) << "6.8: the variable " << names[i] << " is not declared";
      EXPECT_EQ(hldb::getActual<hldb::Variable>(concat->getOperands()->at(i)), expected)
          << "11.4.12: operand " << i << " of the concatenation is " << names[i];
    }
  }
  {
    // line 137, 'assign w_CAT_2 = {r_SIGNED, r_UNSIGNED};'
    const hldb::Net *const target = hldb::findByName<hldb::Net>("w_CAT_2", module->getNets());
    ASSERT_NE(target, nullptr) << "6.7: the net w_CAT_2 is not declared";
    const hldb::ContAssign *found = nullptr;
    for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
      if (hldb::getActual<hldb::Net>(assign->getLhs()) == target) found = assign;
    }
    ASSERT_NE(found, nullptr) << "10.3.2: no continuous assignment drives w_CAT_2";
    const hldb::Operation *const concat = found->getRhs<hldb::Operation>();
    ASSERT_NE(concat, nullptr) << "11.4.12: the value of w_CAT_2 is an operation";
    EXPECT_EQ(concat->getOpType(), vpiConcatOp) << "11.4.12: '{r_SIGNED, r_UNSIGNED}' is a concatenation";
    ASSERT_NE(concat->getOperands(), nullptr) << "11.4.12: the concatenation has no operand";
    ASSERT_EQ(concat->getOperands()->size(), 2u) << "11.4.12: the concatenation has two operands";
    const std::string_view names[] = {"r_SIGNED", "r_UNSIGNED"};
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Variable *const expected = hldb::findByName<hldb::Variable>(names[i], module->getVariables());
      ASSERT_NE(expected, nullptr) << "6.8: the variable " << names[i] << " is not declared";
      EXPECT_EQ(hldb::getActual<hldb::Variable>(concat->getOperands()->at(i)), expected)
          << "11.4.12: operand " << i << " of the concatenation is " << names[i];
    }
  }
  {
    // line 140, 'assign w_CAT_3 = {r_VAL_1, r_VAL_2};'
    const hldb::Net *const target = hldb::findByName<hldb::Net>("w_CAT_3", module->getNets());
    ASSERT_NE(target, nullptr) << "6.7: the net w_CAT_3 is not declared";
    const hldb::ContAssign *found = nullptr;
    for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
      if (hldb::getActual<hldb::Net>(assign->getLhs()) == target) found = assign;
    }
    ASSERT_NE(found, nullptr) << "10.3.2: no continuous assignment drives w_CAT_3";
    const hldb::Operation *const concat = found->getRhs<hldb::Operation>();
    ASSERT_NE(concat, nullptr) << "11.4.12: the value of w_CAT_3 is an operation";
    EXPECT_EQ(concat->getOpType(), vpiConcatOp) << "11.4.12: '{r_VAL_1, r_VAL_2}' is a concatenation";
    ASSERT_NE(concat->getOperands(), nullptr) << "11.4.12: the concatenation has no operand";
    ASSERT_EQ(concat->getOperands()->size(), 2u) << "11.4.12: the concatenation has two operands";
    const std::string_view names[] = {"r_VAL_1", "r_VAL_2"};
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Variable *const expected = hldb::findByName<hldb::Variable>(names[i], module->getVariables());
      ASSERT_NE(expected, nullptr) << "6.8: the variable " << names[i] << " is not declared";
      EXPECT_EQ(hldb::getActual<hldb::Variable>(concat->getOperands()->at(i)), expected)
          << "11.4.12: operand " << i << " of the concatenation is " << names[i];
    }
  }
}

// 9.2.2, 9.4.1, 11.4.7: top.v line 143, 'always #1 r_CLOCK = !r_CLOCK;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ConcatenationClock) {
  const hldb::Module *const module = getModule("concatenation_operator");
  ASSERT_NE(module, nullptr) << "23.2: module 'concatenation_operator' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: concatenation_operator has no procedure";
  const hldb::Variable *const clock = hldb::findByName<hldb::Variable>("r_CLOCK", module->getVariables());
  ASSERT_NE(clock, nullptr) << "6.8: the variable r_CLOCK is not declared";
  const hldb::DelayControl *delay = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Always) continue;
    if (const hldb::DelayControl *const candidate = process->getStmt<hldb::DelayControl>()) delay = candidate;
  }
  ASSERT_NE(delay, nullptr) << "9.4.1: an always procedure starts with the delay control '#1'";
  const hldb::Constant *const amount = delay->getDelay<hldb::Constant>();
  ASSERT_NE(amount, nullptr) << "9.4.1: the delay is a constant";
  EXPECT_EQ(amount->getDecompile(), std::string_view("1")) << "9.4.1: '#1'";
  const hldb::Assignment *const assignment = delay->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr) << "10.4.1: the delayed statement is an assignment";
  EXPECT_TRUE(assignment->getBlocking()) << "10.4.1: '=' is a blocking assignment";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), clock) << "10.4.1: the assignment writes r_CLOCK";
  const hldb::Operation *const negation = assignment->getRhs<hldb::Operation>();
  ASSERT_NE(negation, nullptr) << "11.4.7: the value is an operation";
  EXPECT_EQ(negation->getOpType(), vpiNotOp) << "11.4.7: '!r_CLOCK' is a logical negation";
  ASSERT_NE(negation->getOperands(), nullptr) << "11.4.7: the negation has no operand";
  ASSERT_EQ(negation->getOperands()->size(), 1u) << "11.4.7: the negation has one operand";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(negation->getOperands()->at(0)), clock) << "11.4.7: '!r_CLOCK'";
}

// 9.4.2, 10.4.2, 11.4.12, 11.5.1: top.v lines 146-149, 'always @(posedge r_CLOCK) begin r_SHIFT_REG[7:0] <=
// {r_SHIFT_REG[6:0], r_SHIFT_REG[7]}; end'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ConcatenationShiftRegister) {
  const hldb::Module *const module = getModule("concatenation_operator");
  ASSERT_NE(module, nullptr) << "23.2: module 'concatenation_operator' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: concatenation_operator has no procedure";
  const hldb::EventControl *control = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Always) continue;
    if (const hldb::EventControl *const candidate = process->getStmt<hldb::EventControl>()) control = candidate;
  }
  ASSERT_NE(control, nullptr) << "9.4.2: an always procedure starts with an event control";
  const hldb::Variable *const clock = hldb::findByName<hldb::Variable>("r_CLOCK", module->getVariables());
  ASSERT_NE(clock, nullptr) << "6.8: the variable r_CLOCK is not declared";
  const hldb::Operation *const edge = control->getCondition<hldb::Operation>();
  ASSERT_NE(edge, nullptr) << "9.4.2: the event is an edge";
  EXPECT_EQ(edge->getOpType(), vpiPosedgeOp) << "9.4.2: 'posedge r_CLOCK'";
  ASSERT_NE(edge->getOperands(), nullptr) << "9.4.2: the edge has no operand";
  ASSERT_EQ(edge->getOperands()->size(), 1u) << "9.4.2: the edge has one operand";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(edge->getOperands()->at(0)), clock) << "9.4.2: the edge is on r_CLOCK";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the controlled statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 1u) << "9.3.1: the block holds one assignment";
  const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(0));
  ASSERT_NE(assignment, nullptr) << "10.4.2: the statement is an assignment";
  EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
  const hldb::Variable *const shiftReg = hldb::findByName<hldb::Variable>("r_SHIFT_REG", module->getVariables());
  ASSERT_NE(shiftReg, nullptr) << "6.8: the variable r_SHIFT_REG is not declared";
  const hldb::PartSelect *const target = assignment->getLhs<hldb::PartSelect>();
  ASSERT_NE(target, nullptr) << "10.4.2, 11.5.1: the assignment writes the part-select r_SHIFT_REG[7:0]";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(target->getPrefix()), shiftReg) << "11.5.1: the target selects r_SHIFT_REG";
  const hldb::Operation *const concat = assignment->getRhs<hldb::Operation>();
  ASSERT_NE(concat, nullptr) << "11.4.12: the value is an operation";
  EXPECT_EQ(concat->getOpType(), vpiConcatOp) << "11.4.12: '{r_SHIFT_REG[6:0], r_SHIFT_REG[7]}' is a concatenation";
  ASSERT_NE(concat->getOperands(), nullptr) << "11.4.12: the concatenation has no operand";
  ASSERT_EQ(concat->getOperands()->size(), 2u) << "11.4.12: the concatenation has two operands";
  const hldb::PartSelect *const high = any_cast<hldb::PartSelect>(concat->getOperands()->at(0));
  ASSERT_NE(high, nullptr) << "11.5.1: the first operand is the part-select r_SHIFT_REG[6:0]";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(high->getPrefix()), shiftReg) << "11.5.1: it selects r_SHIFT_REG";
  ASSERT_NE(high->getRange(), nullptr) << "11.5.1: r_SHIFT_REG[6:0] has a range";
  const hldb::Constant *const left = high->getRange()->getLeftExpr<hldb::Constant>();
  ASSERT_NE(left, nullptr) << "11.5.1: the left bound of r_SHIFT_REG[6:0] is a constant";
  EXPECT_EQ(left->getDecompile(), std::string_view("6")) << "11.5.1: r_SHIFT_REG[6:0]";
  const hldb::BitSelect *const low = any_cast<hldb::BitSelect>(concat->getOperands()->at(1));
  ASSERT_NE(low, nullptr) << "11.5.1: the second operand is the bit-select r_SHIFT_REG[7]";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(low->getPrefix()), shiftReg) << "11.5.1: it selects r_SHIFT_REG";
  const hldb::Constant *const index = low->getIndex<hldb::Constant>();
  ASSERT_NE(index, nullptr) << "11.5.1: the index of r_SHIFT_REG[7] is a constant";
  EXPECT_EQ(index->getDecompile(), std::string_view("7")) << "11.5.1: r_SHIFT_REG[7]";
}

// 6.20.2: top.v lines 156 and 158, 'parameter c_MULTIPLIER = 4'b0010;', 'parameter WIDTH = 1;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ReplicationParameters) {
  const hldb::Module *const module = getModule("replication_operator");
  ASSERT_NE(module, nullptr) << "module 'replication_operator' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"c_MULTIPLIER", "4'b0010"},
      {"WIDTH", "1"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_FALSE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is not a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

// 6.8: top.v line 154, 'reg [3:0] r_VAL_1 = 4'b0111;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ReplicationInitializer) {
  const hldb::Module *const module = getModule("replication_operator");
  ASSERT_NE(module, nullptr) << "23.2: module 'replication_operator' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_VAL_1", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'r_VAL_1' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: r_VAL_1 has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("4'b0111")) << "6.8: r_VAL_1 is initialized to 4'b0111";
  }
}

// 27.5, 11.4.12.1: top.v lines 161-168, 'generate if (WIDTH > 1) begin assign connection = { {WIDTH-1{1'b0}},
// 1'b1 }; end else begin assign connection = 1'b1 ; end endgenerate'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ReplicationGenerateIf) {
  const hldb::Module *const module = getModule("replication_operator");
  ASSERT_NE(module, nullptr) << "23.2: module 'replication_operator' not found";
  ASSERT_NE(module->getGenStmts(), nullptr) << "27.3: replication_operator has no generate region";
  ASSERT_EQ(module->getGenStmts()->size(), 1u) << "27.3: one generate region";
  const hldb::GenRegion *const region = any_cast<hldb::GenRegion>(module->getGenStmts()->at(0));
  ASSERT_NE(region, nullptr) << "27.3: 'generate ... endgenerate' is a generate region";
  ASSERT_NE(region->getStmts(), nullptr) << "27.3: the generate region is empty";
  ASSERT_EQ(region->getStmts()->size(), 1u) << "27.3: the region holds one conditional generate construct";
  const hldb::GenIfElse *const choice = any_cast<hldb::GenIfElse>(region->getStmts()->at(0));
  ASSERT_NE(choice, nullptr) << "27.5: 'if (WIDTH > 1) ... else ...' is an if-else generate construct";
  const hldb::Operation *const condition = choice->getCondition<hldb::Operation>();
  ASSERT_NE(condition, nullptr) << "27.5: the condition is an operation";
  EXPECT_EQ(condition->getOpType(), vpiGtOp) << "27.5, 11.4.4: 'WIDTH > 1'";
  const hldb::Parameter *const width = hldb::findByName<hldb::Parameter>("WIDTH", module->getParameters());
  ASSERT_NE(width, nullptr) << "6.20.2: the parameter WIDTH is not declared";
  ASSERT_NE(condition->getOperands(), nullptr) << "11.4.4: the comparison has no operand";
  ASSERT_EQ(condition->getOperands()->size(), 2u) << "11.4.4: the comparison has two operands";
  EXPECT_EQ(hldb::getActual<hldb::Parameter>(condition->getOperands()->at(0)), width)
      << "27.5: 'WIDTH > 1' reads WIDTH";
  const hldb::Net *const connection = hldb::findByName<hldb::Net>("connection", module->getNets());
  ASSERT_NE(connection, nullptr) << "6.7: the net connection is not declared";
  {
    // begin assign connection = { {WIDTH-1{1'b0}}, 1'b1 }; end
    const hldb::GenBlock *const block = choice->getStmt<hldb::GenBlock>();
    ASSERT_NE(block, nullptr) << "27.5: the if branch is a generate block";
    ASSERT_NE(block->getContAssigns(), nullptr) << "10.3.2: the if branch has no continuous assignment";
    ASSERT_EQ(block->getContAssigns()->size(), 1u) << "10.3.2: the if branch has one continuous assignment";
    const hldb::ContAssign *const assign = block->getContAssigns()->at(0);
    EXPECT_EQ(hldb::getActual<hldb::Net>(assign->getLhs()), connection) << "10.3.2: the assignment drives connection";
    const hldb::Operation *const concat = assign->getRhs<hldb::Operation>();
    ASSERT_NE(concat, nullptr) << "11.4.12: the value is an operation";
    EXPECT_EQ(concat->getOpType(), vpiConcatOp) << "11.4.12: '{ {WIDTH-1{1'b0}}, 1'b1 }' is a concatenation";
    ASSERT_NE(concat->getOperands(), nullptr) << "11.4.12: the concatenation has no operand";
    ASSERT_EQ(concat->getOperands()->size(), 2u) << "11.4.12: the concatenation has two operands";
    const hldb::Operation *const replication = any_cast<hldb::Operation>(concat->getOperands()->at(0));
    ASSERT_NE(replication, nullptr) << "11.4.12.1: the first operand is an operation";
    EXPECT_EQ(replication->getOpType(), vpiMultiConcatOp) << "11.4.12.1: '{WIDTH-1{1'b0}}' is a replication";
    const hldb::Constant *const one = any_cast<hldb::Constant>(concat->getOperands()->at(1));
    ASSERT_NE(one, nullptr) << "11.4.12: the second operand is a constant";
    EXPECT_EQ(one->getDecompile(), std::string_view("1'b1")) << "11.4.12: the second operand is 1'b1";
  }
  {
    // else begin assign connection = 1'b1 ; end
    const hldb::GenBlock *const block = choice->getElseStmt<hldb::GenBlock>();
    ASSERT_NE(block, nullptr) << "27.5: the else branch is a generate block";
    ASSERT_NE(block->getContAssigns(), nullptr) << "10.3.2: the else branch has no continuous assignment";
    ASSERT_EQ(block->getContAssigns()->size(), 1u) << "10.3.2: the else branch has one continuous assignment";
    const hldb::ContAssign *const assign = block->getContAssigns()->at(0);
    EXPECT_EQ(hldb::getActual<hldb::Net>(assign->getLhs()), connection) << "10.3.2: the assignment drives connection";
    const hldb::Constant *const one = assign->getRhs<hldb::Constant>();
    ASSERT_NE(one, nullptr) << "10.3.2: the else branch assigns a constant";
    EXPECT_EQ(one->getDecompile(), std::string_view("1'b1")) << "10.3.2: 'assign connection = 1'b1 ;'";
  }
}

// 23.2.2.1: top.v lines 173-179, 'module Shift (A, Y1, Y2); input [7:0] A; output [7:0] Y1, Y2;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ShiftPorts) {
  const hldb::Module *const module = getModule("Shift");
  ASSERT_NE(module, nullptr) << "module 'Shift' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"A", vpiInput},
      {"Y1", vpiOutput},
      {"Y2", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.8, 23.2.2.1: top.v line 181, 'reg [7:0] Y1, Y2;' completes the outputs as variables.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ShiftDeclarations) {
  const hldb::Module *const module = getModule("Shift");
  ASSERT_NE(module, nullptr) << "module 'Shift' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("A", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'A' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: A is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("A", module->getVariables()), nullptr)
        << "6.5: A is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("Y1", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'Y1' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: Y1 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("Y1", module->getNets()), nullptr) << "6.5: Y1 is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("Y2", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'Y2' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: Y2 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("Y2", module->getNets()), nullptr) << "6.5: Y2 is a variable, not a net";
  }
}

// 6.20.2: top.v line 181, 'parameter B=3;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ShiftParameter) {
  const hldb::Module *const module = getModule("Shift");
  ASSERT_NE(module, nullptr) << "module 'Shift' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"B", "3"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_FALSE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is not a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

// 9.4.2, 10.4.1, 11.4.10: top.v lines 185-193, 'always @(A) begin Y1=A<<B; Y2=A>>B; end'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, ShiftBody) {
  const hldb::Module *const module = getModule("Shift");
  ASSERT_NE(module, nullptr) << "23.2: module 'Shift' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: Shift has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: Shift has one always procedure";
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure starts with an event control";
  const hldb::Net *const a = hldb::findByName<hldb::Net>("A", module->getNets());
  ASSERT_NE(a, nullptr) << "23.2.2.1: the input A is a net";
  EXPECT_EQ(hldb::getActual<hldb::Net>(control->getCondition()), a) << "9.4.2: '@(A)' waits for a change of A";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the controlled statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 2u) << "9.3.1: the block holds two assignments";
  const hldb::Parameter *const b = hldb::findByName<hldb::Parameter>("B", module->getParameters());
  ASSERT_NE(b, nullptr) << "6.20.2: the parameter B is not declared";
  struct Expected {
    std::string_view m_target;
    int32_t m_opType;
    std::string_view m_text;
  };
  const Expected expected[] = {
      {"Y1", vpiLShiftOp, "A<<B"},
      {"Y2", vpiRShiftOp, "A>>B"},
  };
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(i));
    ASSERT_NE(assignment, nullptr) << "10.4.1: statement " << i << " is an assignment";
    EXPECT_TRUE(assignment->getBlocking()) << "10.4.1: '=' is a blocking assignment";
    const hldb::Variable *const target = hldb::findByName<hldb::Variable>(expected[i].m_target, module->getVariables());
    ASSERT_NE(target, nullptr) << "6.8: the variable " << expected[i].m_target << " is not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), target)
        << "10.4.1: statement " << i << " writes " << expected[i].m_target;
    const hldb::Operation *const shift = assignment->getRhs<hldb::Operation>();
    ASSERT_NE(shift, nullptr) << "11.4.10: the value of statement " << i << " is an operation";
    EXPECT_EQ(shift->getOpType(), expected[i].m_opType) << "11.4.10: '" << expected[i].m_text << "'";
    ASSERT_NE(shift->getOperands(), nullptr) << "11.4.10: the shift has no operand";
    ASSERT_EQ(shift->getOperands()->size(), 2u) << "11.4.10: the shift has two operands";
    EXPECT_EQ(hldb::getActual<hldb::Net>(shift->getOperands()->at(0)), a) << "11.4.10: A is shifted";
    EXPECT_EQ(hldb::getActual<hldb::Parameter>(shift->getOperands()->at(1)), b) << "11.4.10: the shift amount is B";
  }
}

// 23.2.2.1: top.v lines 197-203, 'module SShift (A, Y1, Y2); input [7:0] A; output [7:0] Y1, Y2;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, SShiftPorts) {
  const hldb::Module *const module = getModule("SShift");
  ASSERT_NE(module, nullptr) << "module 'SShift' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"A", vpiInput},
      {"Y1", vpiOutput},
      {"Y2", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.8, 23.2.2.1: top.v line 205, 'reg [7:0] Y1, Y2;' completes the outputs as variables.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, SShiftDeclarations) {
  const hldb::Module *const module = getModule("SShift");
  ASSERT_NE(module, nullptr) << "module 'SShift' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("A", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'A' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: A is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("A", module->getVariables()), nullptr)
        << "6.5: A is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("Y1", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'Y1' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: Y1 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("Y1", module->getNets()), nullptr) << "6.5: Y1 is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("Y2", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'Y2' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: Y2 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("Y2", module->getNets()), nullptr) << "6.5: Y2 is a variable, not a net";
  }
}

// 6.20.2: top.v line 205, 'parameter B=3;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, SShiftParameter) {
  const hldb::Module *const module = getModule("SShift");
  ASSERT_NE(module, nullptr) << "module 'SShift' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"B", "3"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_FALSE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is not a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

// 9.4.2, 10.4.1, 11.4.10: top.v lines 209-217, 'always @(A) begin Y1=A<<<B; Y2=A>>>B; end'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, SShiftBody) {
  const hldb::Module *const module = getModule("SShift");
  ASSERT_NE(module, nullptr) << "23.2: module 'SShift' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: SShift has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: SShift has one always procedure";
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure starts with an event control";
  const hldb::Net *const a = hldb::findByName<hldb::Net>("A", module->getNets());
  ASSERT_NE(a, nullptr) << "23.2.2.1: the input A is a net";
  EXPECT_EQ(hldb::getActual<hldb::Net>(control->getCondition()), a) << "9.4.2: '@(A)' waits for a change of A";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the controlled statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 2u) << "9.3.1: the block holds two assignments";
  const hldb::Parameter *const b = hldb::findByName<hldb::Parameter>("B", module->getParameters());
  ASSERT_NE(b, nullptr) << "6.20.2: the parameter B is not declared";
  struct Expected {
    std::string_view m_target;
    int32_t m_opType;
    std::string_view m_text;
  };
  const Expected expected[] = {
      {"Y1", vpiArithLShiftOp, "A<<<B"},
      {"Y2", vpiArithRShiftOp, "A>>>B"},
  };
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(i));
    ASSERT_NE(assignment, nullptr) << "10.4.1: statement " << i << " is an assignment";
    EXPECT_TRUE(assignment->getBlocking()) << "10.4.1: '=' is a blocking assignment";
    const hldb::Variable *const target = hldb::findByName<hldb::Variable>(expected[i].m_target, module->getVariables());
    ASSERT_NE(target, nullptr) << "6.8: the variable " << expected[i].m_target << " is not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), target)
        << "10.4.1: statement " << i << " writes " << expected[i].m_target;
    const hldb::Operation *const shift = assignment->getRhs<hldb::Operation>();
    ASSERT_NE(shift, nullptr) << "11.4.10: the value of statement " << i << " is an operation";
    EXPECT_EQ(shift->getOpType(), expected[i].m_opType) << "11.4.10: '" << expected[i].m_text << "'";
    ASSERT_NE(shift->getOperands(), nullptr) << "11.4.10: the shift has no operand";
    ASSERT_EQ(shift->getOperands()->size(), 2u) << "11.4.10: the shift has two operands";
    EXPECT_EQ(hldb::getActual<hldb::Net>(shift->getOperands()->at(0)), a) << "11.4.10: A is shifted";
    EXPECT_EQ(hldb::getActual<hldb::Parameter>(shift->getOperands()->at(1)), b) << "11.4.10: the shift amount is B";
  }
}

// 6.7, 6.8: testbench.v lines 2 and 18-20, 'reg clk;', 'reg [15:0] D = 1;', 'reg [3:0] S = 0;',
// 'wire M2,M4,M8,M16;'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("M2", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'M2' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: M2 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("M2", module->getVariables()), nullptr)
        << "6.5: M2 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("M4", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'M4' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: M4 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("M4", module->getVariables()), nullptr)
        << "6.5: M4 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("M8", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'M8' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: M8 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("M8", module->getVariables()), nullptr)
        << "6.5: M8 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("M16", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'M16' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: M16 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("M16", module->getVariables()), nullptr)
        << "6.5: M16 is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("clk", module->getNets()), nullptr) << "6.5: clk is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("D", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'D' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 16u) << "6.9.1: D is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("D", module->getNets()), nullptr) << "6.5: D is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("S", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'S' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: S is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("S", module->getNets()), nullptr) << "6.5: S is a variable, not a net";
  }
}

// 6.8: testbench.v lines 2 and 18-19 -- D and S are initialized, clk is not.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("D", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'D' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: D has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1")) << "6.8: D is initialized to 1";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("S", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'S' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: S has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: S is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: clk is declared without an initializer";
  }
}

// 23.3.2.2: testbench.v lines 22-29, 'top uut ( .S (S ), .D (D ), .M2 (M2 ), .M4 (M4 ), .M8 (M8 ),
// .M16 (M16 ) );'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'uut' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module top is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 6u) << "23.3.2.2: 6 connections by name";
  {
    // .S(S)
    const hldb::NamedArgument *const argument = getArgument(instance, "S");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .S is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .S is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("S", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'S' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .S connects the variable S";
  }
  {
    // .D(D)
    const hldb::NamedArgument *const argument = getArgument(instance, "D");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .D is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .D is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("D", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'D' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .D connects the variable D";
  }
  {
    // .M2(M2)
    const hldb::NamedArgument *const argument = getArgument(instance, "M2");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .M2 is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .M2 is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M2", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M2' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .M2 connects the net M2";
  }
  {
    // .M4(M4)
    const hldb::NamedArgument *const argument = getArgument(instance, "M4");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .M4 is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .M4 is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M4", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M4' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .M4 connects the net M4";
  }
  {
    // .M8(M8)
    const hldb::NamedArgument *const argument = getArgument(instance, "M8");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .M8 is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .M8 is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M8", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M8' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .M8 connects the net M8";
  }
  {
    // .M16(M16)
    const hldb::NamedArgument *const argument = getArgument(instance, "M16");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .M16 is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .M16 is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M16", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M16' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .M16 connects the net M16";
  }
}

// 9.2.1, 9.2.2: testbench.v lines 4 and 31 -- one initial and one always procedure.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TestbenchProcedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"testbench", 1, 1},
  };
  for (const Expected &e : expected) {
    const hldb::Module *const module = getModule(e.m_module);
    ASSERT_NE(module, nullptr) << "23.2: module '" << e.m_module << "' not found";
    size_t initials = 0;
    size_t always = 0;
    if (module->getProcesses() != nullptr) {
      for (const hldb::Process *const process : *module->getProcesses()) {
        if (process->getAnyType() == hldb::AnyType::Initial) ++initials;
        if (process->getAnyType() == hldb::AnyType::Always) ++always;
      }
    }
    EXPECT_EQ(initials, e.m_initials) << "9.2.1: the initial procedures of " << e.m_module;
    EXPECT_EQ(always, e.m_always) << "9.2.2: the always procedures of " << e.m_module;
  }
}

// 9.4.2: testbench.v line 31, 'always @(posedge clk)'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TestbenchEventControl) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Always) continue;
    const hldb::EventControl *const control = process->getStmt<hldb::EventControl>();
    ASSERT_NE(control, nullptr) << "9.4.2: each always procedure of testbench starts with an event control";
    std::vector<const hldb::Any *> events;
    const hldb::Operation *const either = control->getCondition<hldb::Operation>();
    if ((either != nullptr) && (either->getOpType() == vpiEventOrOp) && (either->getOperands() != nullptr)) {
      for (const hldb::Any *const operand : *either->getOperands()) events.emplace_back(operand);
    } else {
      events.emplace_back(control->getCondition());
    }
    std::string text;
    for (const hldb::Any *const event : events) {
      if (!text.empty()) text += " or ";
      const hldb::Operation *const edge = any_cast<hldb::Operation>(event);
      if ((edge == nullptr) || (edge->getOperands() == nullptr) || (edge->getOperands()->size() != 1u)) {
        text += "?";
        continue;
      }
      if (edge->getOpType() == vpiPosedgeOp) {
        text += "posedge ";
      } else if (edge->getOpType() == vpiNegedgeOp) {
        text += "negedge ";
      } else {
        text += "? ";
      }
      const hldb::RefObj *const signal = any_cast<hldb::RefObj>(edge->getOperands()->at(0));
      text += (signal != nullptr) ? std::string(signal->getName()) : std::string("?");
    }
    found.emplace_back(text);
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {"posedge clk"};
  EXPECT_EQ(found, expected) << "9.4.2: the event controls of the always procedures of testbench";
}

// 10.4.2, 11.4.12, 11.4.3: testbench.v lines 31-36, 'begin D <= {D[14:0],D[15]}; S <= S + 1; end' (lines 32
// and 34 are comments)
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TestbenchAlwaysBody) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  const hldb::EventControl *control = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() == hldb::AnyType::Always) control = process->getStmt<hldb::EventControl>();
  }
  ASSERT_NE(control, nullptr) << "9.4.2: the always procedure starts with an event control";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the controlled statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 2u) << "9.3.1: the block holds two assignments";
  const hldb::Variable *const d = hldb::findByName<hldb::Variable>("D", module->getVariables());
  ASSERT_NE(d, nullptr) << "6.8: the variable D is not declared";
  const hldb::Variable *const s = hldb::findByName<hldb::Variable>("S", module->getVariables());
  ASSERT_NE(s, nullptr) << "6.8: the variable S is not declared";
  {
    // D <= {D[14:0],D[15]};
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(0));
    ASSERT_NE(assignment, nullptr) << "10.4.2: the first statement is an assignment";
    EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), d) << "10.4.2: the first assignment writes D";
    const hldb::Operation *const concat = assignment->getRhs<hldb::Operation>();
    ASSERT_NE(concat, nullptr) << "11.4.12: the value is an operation";
    EXPECT_EQ(concat->getOpType(), vpiConcatOp) << "11.4.12: '{D[14:0],D[15]}' is a concatenation";
    ASSERT_NE(concat->getOperands(), nullptr) << "11.4.12: the concatenation has no operand";
    ASSERT_EQ(concat->getOperands()->size(), 2u) << "11.4.12: the concatenation has two operands";
    const hldb::PartSelect *const high = any_cast<hldb::PartSelect>(concat->getOperands()->at(0));
    ASSERT_NE(high, nullptr) << "11.5.1: the first operand is the part-select D[14:0]";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(high->getPrefix()), d) << "11.5.1: the part-select selects D";
    ASSERT_NE(high->getRange(), nullptr) << "11.5.1: D[14:0] has a range";
    const hldb::Constant *const left = high->getRange()->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = high->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "11.5.1: the left bound of D[14:0] is a constant";
    ASSERT_NE(right, nullptr) << "11.5.1: the right bound of D[14:0] is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("14")) << "11.5.1: D[14:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "11.5.1: D[14:0]";
    const hldb::BitSelect *const low = any_cast<hldb::BitSelect>(concat->getOperands()->at(1));
    ASSERT_NE(low, nullptr) << "11.5.1: the second operand is the bit-select D[15]";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(low->getPrefix()), d) << "11.5.1: the bit-select selects D";
    const hldb::Constant *const index = low->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of D[15] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("15")) << "11.5.1: D[15]";
  }
  {
    // S <= S + 1;
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(1));
    ASSERT_NE(assignment, nullptr) << "10.4.2: the second statement is an assignment";
    EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), s) << "10.4.2: the second assignment writes S";
    const hldb::Operation *const sum = assignment->getRhs<hldb::Operation>();
    ASSERT_NE(sum, nullptr) << "11.4.3: the value is an operation";
    EXPECT_EQ(sum->getOpType(), vpiAddOp) << "11.4.3: 'S + 1' is an addition";
    ASSERT_NE(sum->getOperands(), nullptr) << "11.4.3: the addition has no operand";
    ASSERT_EQ(sum->getOperands()->size(), 2u) << "11.4.3: the addition has two operands";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(sum->getOperands()->at(0)), s) << "11.4.3: the first operand is S";
    const hldb::Constant *const one = any_cast<hldb::Constant>(sum->getOperands()->at(1));
    ASSERT_NE(one, nullptr) << "11.4.3: the second operand is a constant";
    EXPECT_EQ(one->getDecompile(), std::string_view("1")) << "11.4.3: 'S + 1'";
  }
}

// 23.3.2.2, 11.4.8: testbench.v line 38, 'assert_tri m2_test(.en(clk), .A(D[0]|D[1]), .B(M2));'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TestbenchCheckerM2) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("m2_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'm2_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'm2_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("assert_tri")) << "23.3.2: m2_test is an instance of assert_tri";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_tri is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: m2_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
  {
    // .en(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "en");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .en is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .en is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .en connects the variable clk";
  }
  {
    // .A(D[0]|D[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Operation *const operation = argument->getHighConn<hldb::Operation>();
    ASSERT_NE(operation, nullptr) << "23.3.2.2: .A connects an expression";
    EXPECT_EQ(operation->getOpType(), vpiBitOrOp) << "11.4.8: 'D[0]|D[1]' is a bitwise or";
  }
  {
    // .B(M2)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .B is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M2", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M2' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .B connects the net M2";
  }
}

// 23.3.2.2, 11.4.8: testbench.v line 39, 'assert_tri m4_test(.en(clk), .A(D[0]|D[1]|D[2]|D[3]),
// .B(M4));'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TestbenchCheckerM4) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("m4_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'm4_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'm4_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("assert_tri")) << "23.3.2: m4_test is an instance of assert_tri";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_tri is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: m4_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
  {
    // .en(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "en");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .en is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .en is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .en connects the variable clk";
  }
  {
    // .A(D[0]|D[1]|D[2]|D[3])
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Operation *const operation = argument->getHighConn<hldb::Operation>();
    ASSERT_NE(operation, nullptr) << "23.3.2.2: .A connects an expression";
    EXPECT_EQ(operation->getOpType(), vpiBitOrOp) << "11.4.8: 'D[0]|D[1]|D[2]|D[3]' is a bitwise or";
  }
  {
    // .B(M4)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .B is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M4", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M4' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .B connects the net M4";
  }
}

// 23.3.2.2, 11.4.7: testbench.v line 40, 'assert_tri m8_test(.en(clk), .A(!S[3]), .B(M8));'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TestbenchCheckerM8) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("m8_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'm8_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'm8_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("assert_tri")) << "23.3.2: m8_test is an instance of assert_tri";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_tri is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: m8_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
  {
    // .en(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "en");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .en is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .en is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .en connects the variable clk";
  }
  {
    // .A(!S[3])
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Operation *const operation = argument->getHighConn<hldb::Operation>();
    ASSERT_NE(operation, nullptr) << "23.3.2.2: .A connects an expression";
    EXPECT_EQ(operation->getOpType(), vpiNotOp) << "11.4.7: '!S[3]' is a logical negation";
  }
  {
    // .B(M8)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .B is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M8", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M8' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .B connects the net M8";
  }
}

// 23.3.2.2, 5.7.1: testbench.v line 41, 'assert_tri m16_test(.en(clk), .A(1'b1), .B(M16));'
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, TestbenchCheckerM16) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("m16_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'm16_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'm16_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("assert_tri")) << "23.3.2: m16_test is an instance of assert_tri";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_tri is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: m16_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
  {
    // .en(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "en");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .en is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .en is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .en connects the variable clk";
  }
  {
    // .A(1'b1)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Constant *const constant = argument->getHighConn<hldb::Constant>();
    ASSERT_NE(constant, nullptr) << "23.3.2.2: .A connects a constant";
    EXPECT_EQ(constant->getDecompile(), std::string_view("1'b1")) << "23.3.2.2: .A connects 1'b1";
  }
  {
    // .B(M16)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .B is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("M16", module->getNets());
    ASSERT_NE(expected, nullptr) << "'M16' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .B connects the net M16";
  }
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsReadVerilogRealValueShiftConcatTest, CheckerModules) {
  {
    // module assert_dff(input clk, input test, input pat);
    const hldb::Module *const module = getModule("assert_dff");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_dff' not found";
    const std::string_view names[] = {"clk", "test", "pat"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_dff has no port";
    ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: assert_dff has 3 ports";
    for (size_t i = 0; i < 3u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_dff";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_dff is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_dff has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_dff has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_dff is an always procedure";
  }
  {
    // module assert_tri(input en, input A, input B);
    const hldb::Module *const module = getModule("assert_tri");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_tri' not found";
    const std::string_view names[] = {"en", "A", "B"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_tri has no port";
    ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: assert_tri has 3 ports";
    for (size_t i = 0; i < 3u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_tri";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_tri is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_tri has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_tri has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_tri is an always procedure";
  }
  {
    // module assert_Z(input clk, input A);
    const hldb::Module *const module = getModule("assert_Z");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_Z' not found";
    const std::string_view names[] = {"clk", "A"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_Z has no port";
    ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: assert_Z has 2 ports";
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_Z";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_Z is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_Z has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_Z has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_Z is an always procedure";
  }
  {
    // module assert_comb(input A, input B);
    const hldb::Module *const module = getModule("assert_comb");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_comb' not found";
    const std::string_view names[] = {"A", "B"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_comb has no port";
    ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: assert_comb has 2 ports";
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_comb";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_comb is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_comb has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_comb has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_comb is an always procedure";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
