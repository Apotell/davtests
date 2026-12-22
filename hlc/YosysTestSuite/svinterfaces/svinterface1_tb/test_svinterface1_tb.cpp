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

// Tests for tests/YosysTestSuite/svinterfaces/svinterface1_tb.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a testbench of TopModule, connected by name. The definition of TopModule (svinterface1.sv)
// is compiled with this file.
// Checked:
//   - 'TopModule u_dut (...);' (line 15) is an instance of module TopModule (23.3.2)
//   - The variables of the testbench, with their widths (6.11), and outfile an integer variable (6.11.2)
//   - The 7 connections by name of u_dut, each to the port of TopModule with that name and to the variable
//     of the same name (23.3.2.2)
//
// Source under test (line numbers match the .v file):
//    1  `timescale 1ns/10ps
//    2
//    3  module svinterface1_tb;
//    4
//    5
//    6    logic clk;
//    7    logic rst;
//    8    logic [21:0] outOther;
//    9    logic [1:0] sig;
//   10    logic [1:0] sig_out;
//   11    logic flip;
//   12    logic [15:0] passThrough;
//   13    integer outfile;
//   14
//   15    TopModule u_dut (
//   16      .clk(clk),
//   17      .rst(rst),
//   18      .outOther(outOther),
//   19      .sig(sig),
//   20      .flip(flip),
//   21      .passThrough(passThrough),
//   22      .sig_out(sig_out)
//   23    );
//   24
//   25    initial begin
//   26      clk = 0;
//   27      while(1) begin
//   28        clk = ~clk;
//   29        #50;
//   30      end
//   31    end
//   32
//   33    initial begin
//   34      outfile = $fopen("output.txt");
//   35      rst = 1;
//   36      sig = 0;
//   37      flip = 0;
//   38      @(posedge clk);
//   39      #(2);
//   40      rst = 0;
//   41      @(posedge clk);
//   42      for(int j=0;j<2;j++) begin
//   43        for(int i=0;i<20;i++) begin
//   44          #(2);
//   45          flip = j;
//   46          sig = i;
//   47          @(posedge clk);
//   48        end
//   49      end
//   50      $finish;
//   51    end
//   52
//   53    always @(negedge clk) begin
//   54      $fdisplay(outfile, "%d %d %d", outOther, sig_out, passThrough);
//   55    end
//   56
//   57  endmodule

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestSuiteSvinterface1TbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "svinterface1_tb.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("svinterface1_tb", m_design->getAllModules());
  }
  // The net 'name' of 'module': a wire of 'width' bits.
  static void expectWire(const hldb::Module *module, std::string_view name, uint64_t width) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(name, module->getNets());
    ASSERT_NE(net, nullptr) << "net '" << name << "' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << name;
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), width) << name;
  }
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

// 6.11: the variables of the testbench, logic vectors and the integer outfile.
TEST_F(YosysTestSuiteSvinterface1TbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  expectVariable(top, "clk", 1);
  expectVariable(top, "rst", 1);
  expectVariable(top, "outOther", 22);
  expectVariable(top, "sig", 2);
  expectVariable(top, "sig_out", 2);
  expectVariable(top, "flip", 1);
  expectVariable(top, "passThrough", 16);
  expectVariable(top, "outfile", 32, hldb::AnyType::IntegerTypespec);
}

// 23.3.2.2: line 15, each port of u_dut is connected by name.
TEST_F(YosysTestSuiteSvinterface1TbVTest, InstanceUDut) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_dut", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'u_dut' not found";
  const hldb::Module *const definition = hldb::findByDefName<hldb::Module>("TopModule", m_design->getAllModules());
  ASSERT_NE(definition, nullptr) << "module 'TopModule' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: u_dut shall be an instance of a module";
  EXPECT_EQ(type->getDefName(), std::string_view("TopModule"));
  EXPECT_EQ(type->getModule(), definition) << "23.3.2: u_dut is an instance of TopModule";
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 7u) << "23.3.2: 7 port connections";
  // 23.3.2.2: each named connection binds to the port of TopModule with that name.
  for (std::string_view formal : {"clk", "rst", "outOther", "sig", "flip", "passThrough", "sig_out"}) {
    const hldb::NamedArgument *const argument = getArgument(instance, formal);
    ASSERT_NE(argument, nullptr) << "." << formal << " not connected";
    const hldb::Port *const port = hldb::findByName<hldb::Port>(formal, definition->getPorts());
    ASSERT_NE(port, nullptr) << "port '" << formal << "' of TopModule not found";
    EXPECT_EQ(hldb::getActual<hldb::Port>(argument->getLowConn()), port) << "23.3.2.2: ." << formal;
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << ".clk not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << "23.3.2.2: .clk(clk) connects clk";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "rst");
    ASSERT_NE(argument, nullptr) << ".rst not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .rst is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("rst", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'rst' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << "23.3.2.2: .rst(rst) connects rst";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "outOther");
    ASSERT_NE(argument, nullptr) << ".outOther not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .outOther is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("outOther", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'outOther' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .outOther(outOther) connects outOther";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "sig");
    ASSERT_NE(argument, nullptr) << ".sig not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .sig is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("sig", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'sig' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << "23.3.2.2: .sig(sig) connects sig";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "flip");
    ASSERT_NE(argument, nullptr) << ".flip not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .flip is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("flip", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'flip' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .flip(flip) connects flip";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "passThrough");
    ASSERT_NE(argument, nullptr) << ".passThrough not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .passThrough is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("passThrough", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'passThrough' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .passThrough(passThrough) connects passThrough";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "sig_out");
    ASSERT_NE(argument, nullptr) << ".sig_out not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .sig_out is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("sig_out", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'sig_out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .sig_out(sig_out) connects sig_out";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
