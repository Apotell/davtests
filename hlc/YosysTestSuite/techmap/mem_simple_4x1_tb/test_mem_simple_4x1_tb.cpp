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

// Tests for tests/YosysTestSuite/techmap/mem_simple_4x1_tb.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a testbench of module uut, connected by position. The definition of uut
// (mem_simple_4x1_uut.v, 'module uut (clk, rst, out, counter);') is compiled with this file.
// Checked:
//   - 'uut uut (clk, rst, out, counter);' (line 7) is an instance of module uut (23.3.2)
//   - clk and rst are variables, out and counter nets, with their widths (6.5)
//   - The four connections by position of uut bind, in order, to the ports of uut (23.3.2.1)
//   - Three initial procedures and one always procedure (9.2)
//
// Source under test (line numbers match the .v file):
//    1  module tb;
//    2
//    3  reg clk, rst;
//    4  wire [7:0] out;
//    5  wire [4:0] counter;
//    6
//    7  uut uut (clk, rst, out, counter);
//    8
//    9  initial begin
//   10      #5 clk <= 0;
//   11      repeat (100) #5 clk <= ~clk;
//   12      #5 $finish;
//   13  end
//   14
//   15  initial begin
//   16      rst <= 1;
//   17      repeat (2) @(posedge clk);
//   18      rst <= 0;
//   19  end
//   20
//   21  always @(posedge clk)
//   22      $display("%d %d %d", rst, out, counter);
//   23
//   24  initial begin
//   25      $dumpfile("mem_simple_4x1_tb.vcd");
//   26      $dumpvars(0, uut);
//   27  end
//   28
//   29  endmodule

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/variable.h>

namespace hlc {

class YosysTestSuiteMemSimple4x1TbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "mem_simple_4x1_tb.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 6.5: lines 3-5, 'reg clk, rst; wire [7:0] out; wire [4:0] counter;'
TEST_F(YosysTestSuiteMemSimple4x1TbVTest, Declarations) {
  const hldb::Module *const module = getModule("tb");
  ASSERT_NE(module, nullptr) << "module 'tb' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: out is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out", module->getVariables()), nullptr)
        << "6.5: out is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("counter", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'counter' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 5u) << "6.9.1: counter is 5 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("counter", module->getVariables()), nullptr)
        << "6.5: counter is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: clk is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("clk", module->getNets()), nullptr) << "6.5: clk is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("rst", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'rst' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: rst is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("rst", module->getNets()), nullptr) << "6.5: rst is a variable, not a net";
  }
}

// 23.3.2.1: line 7, 'uut uut (clk, rst, out, counter);' -- connected by position to the ports of uut,
// 'module uut (clk, rst, out, counter);'.
TEST_F(YosysTestSuiteMemSimple4x1TbVTest, InstanceUut) {
  const hldb::Module *const module = getModule("tb");
  ASSERT_NE(module, nullptr) << "module 'tb' not found";
  const hldb::Module *const definition = getModule("uut");
  ASSERT_NE(definition, nullptr) << "module 'uut' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'uut' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the instance uut shall be an instance of a module";
  EXPECT_EQ(type->getDefName(), std::string_view("uut"));
  EXPECT_EQ(type->getModule(), definition) << "23.3.2: the instance uut is an instance of module uut";
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2.1: four connections by position";
  ASSERT_NE(definition->getPorts(), nullptr);
  ASSERT_EQ(definition->getPorts()->size(), 4u);
  for (size_t i = 0; i < 4; ++i) {
    EXPECT_EQ(hldb::getActual<hldb::Port>(instance->getArguments()->at(i)->getLowConn()),
              definition->getPorts()->at(i))
        << "23.3.2.1: position " << i << " binds to port " << i << " of uut";
  }
  const hldb::Variable *const clk = hldb::findByName<hldb::Variable>("clk", module->getVariables());
  ASSERT_NE(clk, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(instance->getArguments()->at(0)->getHighConn()), clk)
      << "23.3.2.1: position 0 connects clk";
  const hldb::Variable *const rst = hldb::findByName<hldb::Variable>("rst", module->getVariables());
  ASSERT_NE(rst, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(instance->getArguments()->at(1)->getHighConn()), rst)
      << "23.3.2.1: position 1 connects rst";
  const hldb::Net *const out = hldb::findByName<hldb::Net>("out", module->getNets());
  ASSERT_NE(out, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(instance->getArguments()->at(2)->getHighConn()), out)
      << "23.3.2.1: position 2 connects out";
  const hldb::Net *const counter = hldb::findByName<hldb::Net>("counter", module->getNets());
  ASSERT_NE(counter, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(instance->getArguments()->at(3)->getHighConn()), counter)
      << "23.3.2.1: position 3 connects counter";
}

// 9.2.1, 9.2.2: three initial procedures (lines 9, 15, 24) and one always procedure (line 21).
TEST_F(YosysTestSuiteMemSimple4x1TbVTest, Processes) {
  const hldb::Module *const module = getModule("tb");
  ASSERT_NE(module, nullptr) << "module 'tb' not found";
  ASSERT_NE(module->getProcesses(), nullptr);
  size_t initials = 0;
  size_t always = 0;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() == hldb::AnyType::Initial) ++initials;
    if (process->getAnyType() == hldb::AnyType::Always) ++always;
  }
  EXPECT_EQ(initials, 3u) << "9.2.1: initial procedures at lines 9, 15 and 24";
  EXPECT_EQ(always, 1u) << "9.2.2: one always procedure, at line 21";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
