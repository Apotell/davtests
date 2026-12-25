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

// Tests for tests/YosysTests/misc/pmux2shiftx_2/top.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a case statement assigning an output net procedurally.
// (The original flow runs Yosys on this file alone and does not simulate it; the file is compiled as it is
// read there.)
// Checked:
//   - 23.2.2.2, 6.10: the ports i (8 bits) and o, both nets
//   - 9.4.2.2, 12.5, 10.4.2: the always @* case statement on i[6:3], its labels and assignments
//   - 10.4.2, 6.5: o is a net assigned procedurally: IllegalWireLhs
//
// Source under test (line numbers match the .v file):
//    1  module top(input [7:0] i, output o);
//    2  always @*
//    3  case (i[6:3])
//    4      4: o <= i[0];
//    5      3: o <= i[2];
//    6      7: o <= i[3];
//    7      default: o <= 1'b0;
//    8  endcase
//    9  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/bit_select.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsPmux2shiftx2TopTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "top.hlc"}); }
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
  // The text of a simple expression: a name, a constant, a bit- or part-select, or an operation on those
  // (binary operations in parentheses, the conditional operator as '(c ? a : b)').
  static std::string text(const hldb::Any *expr) {
    if (expr == nullptr) return "<null>";
    if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return std::string(ref->getName());
    if (const hldb::Constant *const constant = any_cast<hldb::Constant>(expr)) {
      return std::string(constant->getDecompile());
    }
    if (const hldb::BitSelect *const select = any_cast<hldb::BitSelect>(expr)) {
      return text(select->getPrefix()) + "[" + text(select->getIndex()) + "]";
    }
    if (const hldb::PartSelect *const select = any_cast<hldb::PartSelect>(expr)) {
      if (select->getRange() == nullptr) return "?";
      return text(select->getPrefix()) + "[" + text(select->getRange()->getLeftExpr()) + ":" +
             text(select->getRange()->getRightExpr()) + "]";
    }
    const hldb::Operation *const operation = any_cast<hldb::Operation>(expr);
    if ((operation == nullptr) || (operation->getOperands() == nullptr)) return "?";
    std::vector<std::string> operands;
    for (const hldb::Any *const operand : *operation->getOperands()) operands.emplace_back(text(operand));
    const int32_t type = operation->getOpType();
    if ((type == vpiConditionOp) && (operands.size() == 3u)) {
      return "(" + operands[0] + " ? " + operands[1] + " : " + operands[2] + ")";
    }
    static const std::map<int32_t, std::string_view> symbols = {{vpiAddOp, "+"},
                                                                {vpiSubOp, "-"},
                                                                {vpiMultOp, "*"},
                                                                {vpiBitOrOp, "|"},
                                                                {vpiBitAndOp, "&"},
                                                                {vpiLogAndOp, "&&"},
                                                                {vpiLogOrOp, "||"},
                                                                {vpiNotOp, "!"},
                                                                {vpiUnaryAndOp, "&"},
                                                                {vpiBitNegOp, "~"},
                                                                {vpiEqOp, "=="},
                                                                {vpiLShiftOp, "<<"},
                                                                {vpiLtOp, "<"},
                                                                {vpiGtOp, ">"},
                                                                {vpiPosedgeOp, "posedge "},
                                                                {vpiNegedgeOp, "negedge "}};
    const std::map<int32_t, std::string_view>::const_iterator symbol = symbols.find(type);
    if (symbol == symbols.end()) return "?";
    if (operands.size() == 1u) return std::string(symbol->second) + operands[0];
    if (operands.size() == 2u) return "(" + operands[0] + " " + std::string(symbol->second) + " " + operands[1] + ")";
    return "?";
  }
};

// 23.2.2.2: line 1, 'module top(input [7:0] i, output o);'
TEST_F(YosysTestsPmux2shiftx2TopTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"i", vpiInput},
      {"o", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: 2 ports";
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.10, 23.2.2.2: line 1 -- ports declared without a data type are nets, o included.
TEST_F(YosysTestsPmux2shiftx2TopTest, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("i", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'i' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: i is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("i", module->getVariables()), nullptr)
        << "6.5: i is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("o", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'o' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: o is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("o", module->getVariables()), nullptr)
        << "6.5: o is a net, not a variable";
  }
}

// 9.4.2.2, 12.5, 10.4.2: lines 2-8, 'always @* case (i[6:3]) 4: o <= i[0]; 3: o <= i[2]; 7: o <= i[3];
// default: o <= 1'b0; endcase'
TEST_F(YosysTestsPmux2shiftx2TopTest, TopCase) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: top has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: top has one always procedure";
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure starts with an event control";
  EXPECT_TRUE(control->getIsImplicitControl()) << "9.4.2.2: '@*' is an implicit event expression";
  const hldb::CaseStmt *const choice = control->getStmt<hldb::CaseStmt>();
  ASSERT_NE(choice, nullptr) << "12.5: the controlled statement is a case statement";
  EXPECT_EQ(choice->getCaseType(), vpiCaseExact) << "12.5: a case statement (not casex or casez)";
  EXPECT_EQ(text(choice->getCondition()), std::string_view("i[6:3]")) << "12.5: the case expression is i[6:3]";
  ASSERT_NE(choice->getCaseItems(), nullptr) << "12.5: the case statement has no item";
  ASSERT_EQ(choice->getCaseItems()->size(), 4u) << "12.5: three items and a default";
  struct Expected {
    std::string_view m_label;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"4", "i[0]"},
      {"3", "i[2]"},
      {"7", "i[3]"},
      {"", "1'b0"},
  };
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::CaseItem *const item = choice->getCaseItems()->at(i);
    if (expected[i].m_label.empty()) {
      EXPECT_EQ(item->getExprs(), nullptr) << "12.5: the last item is the default";
    } else {
      ASSERT_NE(item->getExprs(), nullptr) << "12.5: item " << i << " has no expression";
      ASSERT_EQ(item->getExprs()->size(), 1u) << "12.5: item " << i << " has one expression";
      EXPECT_EQ(text(item->getExprs()->at(0)), expected[i].m_label) << "12.5: the label of item " << i;
    }
    const hldb::Assignment *const assignment = item->getStmt<hldb::Assignment>();
    ASSERT_NE(assignment, nullptr) << "10.4.2: the statement of item " << i << " is an assignment";
    EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: item " << i << " uses '<='";
    EXPECT_EQ(text(assignment->getLhs()), std::string_view("o")) << "10.4.2: item " << i << " writes o";
    EXPECT_EQ(text(assignment->getRhs()), expected[i].m_value) << "10.4.2: the value of item " << i;
  }
}

// 10.4.2, 6.5: lines 4-7 -- the left-hand side of a procedural assignment shall be a variable, and the
// output o is a net (it is declared without a data type).
TEST_F(YosysTestsPmux2shiftx2TopTest, ReportsIllegalWireLhs) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"o", 4, 8},
      {"o", 5, 8},
      {"o", 6, 8},
      {"o", 7, 14},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::IllegalWireLhs, e.m_name, e.m_line, e.m_column), nullptr)
        << "10.4.2: the net o is assigned procedurally at line " << e.m_line;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
