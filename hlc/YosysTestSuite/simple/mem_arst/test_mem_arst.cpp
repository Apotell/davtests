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

// Tests for tests/YosysTestSuite/simple/mem_arst.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: the redeclaration of an ANSI port, and procedural assignments to that port.
// Checked:
//   - 'reg [DataWidth-1:0] Data_o;' (line 13) declares again the port Data_o of the ANSI list of ports, which is
//     an error (23.2.2.2): CompIllegalPortRedeclaration and CompDuplicateDeclaration, at Data_o
//   - Data_o is then the port of the list: an output declared without a data type is a net (23.2.2.3), and a
//     procedural assignment shall not assign a net (10.4): IllegalWireLhs at lines 26 and 34
//   - AddrWidth and DataWidth are parameters, Size a local parameter (6.20.4)
//   - (* gentb_constant = 1 *) belongs to the port Reset_n_i, (* mem2reg *) to the variable Mem (5.12)
// Not checked:
//   - The model check IllegalPropertyValue that HLC also reports at lines 26 and 34
//
// Source under test (line numbers match the .v file):
//    1
//    2  module MyMem #(
//    3    parameter AddrWidth = 4,
//    4    parameter DataWidth = 4) (
//    5    (* gentb_constant = 1 *)
//    6    input                  Reset_n_i,
//    7    input                  Clk_i,
//    8    input  [AddrWidth-1:0] Addr_i,
//    9    input  [DataWidth-1:0] Data_i,
//   10    output [DataWidth-1:0] Data_o,
//   11    input                  WR_i);
//   12
//   13    reg [DataWidth-1:0] Data_o;
//   14
//   15    localparam Size = 2**AddrWidth;
//   16
//   17    (* mem2reg *)
//   18    reg [DataWidth-1:0] Mem[Size-1:0];
//   19
//   20    integer i;
//   21
//   22    always @(negedge Reset_n_i or posedge Clk_i)
//   23    begin
//   24      if (!Reset_n_i)
//   25      begin
//   26        Data_o <= 'bx;
//   27        for (i=0; i<Size; i=i+1)
//   28        begin
//   29          Mem[i] <= 0;
//   30        end
//   31      end
//   32      else
//   33      begin
//   34        Data_o <= Mem[Addr_i];
//   35        if (WR_i)
//   36        begin
//   37          Mem[Addr_i] <= Data_i;
//   38        end
//   39      end
//   40    end
//   41
//   42  endmodule
//   43

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/attribute.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/variable.h>

namespace hlc {

class YosysTestSuiteMemArstVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "mem_arst.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("MyMem", m_design->getAllModules()); }
};

// 23.2.2.2: line 13, 'reg [DataWidth-1:0] Data_o;' redeclares the ANSI port Data_o.
TEST_F(YosysTestSuiteMemArstVTest, ReportsCompIllegalPortRedeclaration) {
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("Data_o"), 13, 23), nullptr)
      << "23.2.2.2: Data_o is declared in the ANSI list of ports and shall not be declared again";
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("Data_o"), 13, 23), nullptr)
      << "3.13: Data_o is declared twice in the module";
}

// 10.4: lines 26 and 34, 'Data_o <= ...;' -- Data_o is the net port of the list.
TEST_F(YosysTestSuiteMemArstVTest, ReportsIllegalWireLhs) {
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("Data_o"), 26, 7), nullptr)
      << "10.4: a procedural assignment shall not assign the net Data_o";
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("Data_o"), 34, 7), nullptr)
      << "10.4: a procedural assignment shall not assign the net Data_o";
}

// 6.20.4: lines 3-4 declare the parameters AddrWidth and DataWidth in the parameter port list; line 15,
// 'localparam Size = 2**AddrWidth;', a local parameter.
TEST_F(YosysTestSuiteMemArstVTest, Parameters) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'MyMem' not found";
  for (const std::pair<std::string_view, bool> &expected :
       {std::pair<std::string_view, bool>{"AddrWidth", false}, {"DataWidth", false}, {"Size", true}}) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(expected.first, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << expected.first << "' not found";
    EXPECT_EQ(parameter->getLocalParam(), expected.second) << "6.20.4: whether " << expected.first << " is local";
  }
}

// 5.12: lines 5-6, '(* gentb_constant = 1 *) input Reset_n_i'; lines 17-18, '(* mem2reg *) reg ... Mem[...];'
// -- each attribute belongs to the declaration it precedes.
TEST_F(YosysTestSuiteMemArstVTest, AttributesOfTheDeclarations) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'MyMem' not found";
  const hldb::Port *const port = hldb::findByName<hldb::Port>("Reset_n_i", module->getPorts());
  ASSERT_NE(port, nullptr) << "port 'Reset_n_i' not found";
  EXPECT_NE(hldb::findByName<hldb::Attribute>("gentb_constant", port->getAttributes()), nullptr)
      << "5.12: the attribute gentb_constant belongs to the port Reset_n_i";
  const hldb::Variable *const memory = hldb::findByName<hldb::Variable>("Mem", module->getVariables());
  ASSERT_NE(memory, nullptr) << "variable 'Mem' not found";
  EXPECT_NE(hldb::findByName<hldb::Attribute>("mem2reg", memory->getAttributes()), nullptr)
      << "5.12: the attribute mem2reg belongs to the variable Mem";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
