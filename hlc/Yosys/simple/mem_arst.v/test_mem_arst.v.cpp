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

// The redeclaration of an ANSI port, and procedural assignments to it (IEEE 1800-2023 Sec 23.2.2.2,
// Sec 10.4):
//
//   module MyMem #(parameter AddrWidth = 4, parameter DataWidth = 4) (
//     (* gentb_constant = 1 *) input Reset_n_i, input Clk_i, input [AddrWidth-1:0] Addr_i,
//     input [DataWidth-1:0] Data_i, output [DataWidth-1:0] Data_o, input WR_i);
//     reg [DataWidth-1:0] Data_o;                       // line 13
//     localparam Size = 2**AddrWidth;
//     (* mem2reg *) reg [DataWidth-1:0] Mem[Size-1:0];
//     integer i;
//     always @(negedge Reset_n_i or posedge Clk_i) begin
//       if (!Reset_n_i) begin Data_o <= 'bx; ... end   // line 26
//       else begin Data_o <= Mem[Addr_i]; ... end        // line 34
//     end
//
// A port declared in an ANSI list of ports shall not be declared again in the module (Sec 23.2.2.2):
// - CompIllegalPortRedeclaration and CompDuplicateDeclaration for Data_o at line 13.
// Data_o is then the port declared in the list: an output declared without a data type is a net
// (Sec 23.2.2.3), and a procedural assignment shall not assign a net (Sec 10.4):
// - IllegalWireLhs for Data_o at lines 26 and 34.
// HLC also reports its internal model check IllegalPropertyValue at lines 26 and 34; it is not checked.
//
// Source: tests/Yosys/simple/mem_arst.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/attribute.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysMemArstVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "mem_arst.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("MyMem", m_design->getAllModules()); }
};

TEST_F(YosysMemArstVTest, ReportsCompIllegalPortRedeclaration) {
  // line 13: reg [DataWidth-1:0] Data_o;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("Data_o"), 13, 23), nullptr)
      << "Data_o at line 13";
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("Data_o"), 13, 23), nullptr)
      << "Data_o at line 13";
}

TEST_F(YosysMemArstVTest, ReportsIllegalWireLhs) {
  // line 26: Data_o <= 'bx;
  // line 34: Data_o <= Mem[Addr_i];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("Data_o"), 26, 7), nullptr) << "Data_o at line 26";
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("Data_o"), 34, 7), nullptr) << "Data_o at line 34";
}

TEST_F(YosysMemArstVTest, Parameters) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'MyMem' not found";
  for (const std::pair<std::string_view, bool> &expected :
       {std::pair<std::string_view, bool>{"AddrWidth", false}, {"DataWidth", false}, {"Size", true}}) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(expected.first, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << expected.first << "' not found";
    EXPECT_EQ(parameter->getLocalParam(), expected.second) << expected.first;
  }
}

TEST_F(YosysMemArstVTest, AttributesOfTheDeclarations) {
  // (* gentb_constant = 1 *) input Reset_n_i (line 5-6); (* mem2reg *) reg ... Mem[Size-1:0] (lines 17-18).
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr);
  const hldb::Port *const port = hldb::findByName<hldb::Port>("Reset_n_i", module->getPorts());
  ASSERT_NE(port, nullptr) << "port 'Reset_n_i' not found";
  EXPECT_NE(hldb::findByName<hldb::Attribute>("gentb_constant", port->getAttributes()), nullptr);
  const hldb::Variable *const memory = hldb::findByName<hldb::Variable>("Mem", module->getVariables());
  ASSERT_NE(memory, nullptr) << "variable 'Mem' not found";
  EXPECT_NE(hldb::findByName<hldb::Attribute>("mem2reg", memory->getAttributes()), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
