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

// Tests for tests/YosysTests/backends/write_smv_error
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a dual-port RAM top.
// Source under test: tests/YosysTests/backends/write_smv_error/top.v (52 lines); the lines checked are quoted
// with each test.
// Checked:
//   - 23.2.2.2, 23.2.2.3: the ports of top in list order: data_a, data_b, addr_a, addr_b, we_a, we_b, re_a, re_b,
//     clka, clkb inputs (nets), q_a, q_b outputs ('output reg': variables)
//   - 7.4.2: ram is a fixed-size unpacked array [63:0] of 8-bit elements
//   - 9.2.1, 9.2.2, 9.4.2: top has one initial procedure and two always procedures on posedge clka and posedge
//     clkb

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsWriteSmvErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_smv_error.hlc"}); }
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

// 23.2.2.2: top.v lines 1-7, 'module top ( input [7:0] data_a, data_b, input [6:1] addr_a, addr_b,
// input we_a, we_b, re_a, re_b, clka, clkb, output reg [7:0] q_a, q_b );'
TEST_F(YosysTestsWriteSmvErrorTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"data_a", vpiInput}, {"data_b", vpiInput}, {"addr_a", vpiInput}, {"addr_b", vpiInput},
      {"we_a", vpiInput},   {"we_b", vpiInput},   {"re_a", vpiInput},   {"re_b", vpiInput},
      {"clka", vpiInput},   {"clkb", vpiInput},   {"q_a", vpiOutput},   {"q_b", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 12u) << "23.2.2: 12 ports";
  for (size_t i = 0; i < 12u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.5, 23.2.2.3: top.v lines 3-6 -- inputs without a data type are nets, 'output reg' ports
// variables.
TEST_F(YosysTestsWriteSmvErrorTest, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("data_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'data_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: data_a is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("data_a", module->getVariables()), nullptr)
        << "6.5: data_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("data_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'data_b' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: data_b is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("data_b", module->getVariables()), nullptr)
        << "6.5: data_b is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("addr_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'addr_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 6u) << "6.9.1: addr_a is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("addr_a", module->getVariables()), nullptr)
        << "6.5: addr_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("addr_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'addr_b' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 6u) << "6.9.1: addr_b is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("addr_b", module->getVariables()), nullptr)
        << "6.5: addr_b is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("we_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'we_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: we_a is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("we_a", module->getVariables()), nullptr)
        << "6.5: we_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clka", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clka' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clka is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clka", module->getVariables()), nullptr)
        << "6.5: clka is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q_a' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: q_a is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q_a", module->getNets()), nullptr) << "6.5: q_a is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q_b' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: q_b is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q_b", module->getNets()), nullptr) << "6.5: q_b is a variable, not a net";
  }
}

// 7.4.2, 6.8: top.v line 9, 'reg [7:0] ram[63:0];' -- a fixed-size unpacked array of 64 elements of 8 bits
TEST_F(YosysTestsWriteSmvErrorTest, TopRam) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::Variable *const ram = hldb::findByName<hldb::Variable>("ram", module->getVariables());
  ASSERT_NE(ram, nullptr) << "6.8: the variable ram is not declared";
  const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(ram);
  ASSERT_NE(array, nullptr) << "7.4.2: ram is an unpacked array";
  EXPECT_FALSE(array->getPacked()) << "7.4.2: the dimension [63:0] follows the name, so it is unpacked";
  EXPECT_EQ(array->getArrayType(), vpiStaticArray) << "7.4.2: a fixed-size array";
  ASSERT_NE(array->getRange(), nullptr) << "7.4.2: ram has the range [63:0]";
  const hldb::Constant *const left = array->getRange()->getLeftExpr<hldb::Constant>();
  const hldb::Constant *const right = array->getRange()->getRightExpr<hldb::Constant>();
  ASSERT_NE(left, nullptr) << "7.4.2: the left bound of [63:0] is a constant";
  ASSERT_NE(right, nullptr) << "7.4.2: the right bound of [63:0] is a constant";
  EXPECT_EQ(left->getDecompile(), std::string_view("63")) << "7.4.2: ram[63:0]";
  EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "7.4.2: ram[63:0]";
  EXPECT_EQ(hldb::getBitWidth(ram).value_or(0), 8u) << "7.4.1: each element of ram is 8 bits wide";
}

// 9.2.1, 9.2.2: top.v lines 11-50, 'initial begin ... end' and two 'always @ (posedge ...)'.
TEST_F(YosysTestsWriteSmvErrorTest, TopProcedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"top", 1, 2},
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

// 9.4.2: top.v lines 17 and 35, 'always @ (posedge clka)', 'always @ (posedge clkb)'
TEST_F(YosysTestsWriteSmvErrorTest, TopEventControls) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: top has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Always) continue;
    const hldb::EventControl *const control = process->getStmt<hldb::EventControl>();
    ASSERT_NE(control, nullptr) << "9.4.2: each always procedure of top starts with an event control";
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
  const std::vector<std::string> expected = {"posedge clka", "posedge clkb"};
  EXPECT_EQ(found, expected) << "9.4.2: the event controls of the always procedures of top";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
