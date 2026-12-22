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

// Tests for tests/YosysTestSuite/svinterfaces/svinterface_at_top_tb.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a testbench of TopModule, connected by name. The definition of TopModule whose ports match
// the testbench (svinterface_at_top_ref.v, the interface flattened into ports) is compiled with this file.
// Checked:
//   - 'TopModule u_dut (...);' (line 21) is an instance of module TopModule (23.3.2)
//   - The variables of the testbench, with their widths (6.11), and outfile an integer variable (6.11.2)
//   - The 11 connections by name of u_dut, each to the port of TopModule with that name and to the variable
//     of the same name (23.3.2.2)
//
// Source under test (line numbers match the .v file):
//    1  `timescale 1ns/10ps
//    2
//    3  module svinterface_at_top_tb;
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
//   15    logic interfaceInstanceAtTop_setting;
//   16    logic [2:0] interfaceInstanceAtTop_other_setting;
//   17    logic [1:0] interfaceInstanceAtTop_mysig_out;
//   18    logic [15:0] interfaceInstanceAtTop_passThrough;
//   19
//   20
//   21    TopModule u_dut (
//   22      .clk(clk),
//   23      .rst(rst),
//   24      .outOther(outOther),
//   25      .sig(sig),
//   26      .flip(flip),
//   27      .passThrough(passThrough),
//   28      .interfaceInstanceAtTop_setting(interfaceInstanceAtTop_setting),
//   29      .interfaceInstanceAtTop_other_setting(interfaceInstanceAtTop_other_setting),
//   30      .interfaceInstanceAtTop_mysig_out(interfaceInstanceAtTop_mysig_out),
//   31      .interfaceInstanceAtTop_passThrough(interfaceInstanceAtTop_passThrough),
//   32      .sig_out(sig_out)
//   33    );
//   34
//   35    initial begin
//   36      clk = 0;
//   37      while(1) begin
//   38        clk = ~clk;
//   39        #50;
//   40      end
//   41    end
//   42
//   43    initial begin
//   44      outfile = $fopen("output.txt");
//   45      rst = 1;
//   46      interfaceInstanceAtTop_setting = 0;
//   47      sig = 0;
//   48      flip = 0;
//   49      @(posedge clk);
//   50      #(2);
//   51      rst = 0;
//   52      @(posedge clk);
//   53      for(int j=0;j<2;j++) begin
//   54        for(int i=0;i<20;i++) begin
//   55          #(2);
//   56          flip = j;
//   57          sig = i;
//   58          @(posedge clk);
//   59        end
//   60      end
//   61      $finish;
//   62    end
//   63
//   64    always @(negedge clk) begin
//   65      $fdisplay(outfile, "%d %d %d %d", outOther, sig_out, passThrough, interfaceInstanceAtTop_mysig_out);
//   66    end
//   67
//   68  endmodule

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

class YosysTestSuiteSvinterfaceAtTopTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "svinterface_at_top_tb.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("svinterface_at_top_tb", m_design->getAllModules());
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
TEST_F(YosysTestSuiteSvinterfaceAtTopTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  expectVariable(top, "clk", 1);
  expectVariable(top, "rst", 1);
  expectVariable(top, "outOther", 22);
  expectVariable(top, "sig", 2);
  expectVariable(top, "sig_out", 2);
  expectVariable(top, "flip", 1);
  expectVariable(top, "passThrough", 16);
  expectVariable(top, "interfaceInstanceAtTop_setting", 1);
  expectVariable(top, "interfaceInstanceAtTop_other_setting", 3);
  expectVariable(top, "interfaceInstanceAtTop_mysig_out", 2);
  expectVariable(top, "interfaceInstanceAtTop_passThrough", 16);
  expectVariable(top, "outfile", 32, hldb::AnyType::IntegerTypespec);
}

// 23.3.2.2: line 21, each port of u_dut is connected by name.
TEST_F(YosysTestSuiteSvinterfaceAtTopTbVTest, InstanceUDut) {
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
  ASSERT_EQ(instance->getArguments()->size(), 11u) << "23.3.2: 11 port connections";
  // 23.3.2.2: each named connection binds to the port of TopModule with that name.
  for (std::string_view formal :
       {"clk", "rst", "outOther", "sig", "flip", "passThrough", "interfaceInstanceAtTop_setting",
        "interfaceInstanceAtTop_other_setting", "interfaceInstanceAtTop_mysig_out",
        "interfaceInstanceAtTop_passThrough", "sig_out"}) {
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
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop_setting");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop_setting not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .interfaceInstanceAtTop_setting is a connection by name";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_setting", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_setting' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .interfaceInstanceAtTop_setting(interfaceInstanceAtTop_setting) connects "
           "interfaceInstanceAtTop_setting";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop_other_setting");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop_other_setting not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .interfaceInstanceAtTop_other_setting is a connection by name";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_other_setting", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_other_setting' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .interfaceInstanceAtTop_other_setting(interfaceInstanceAtTop_other_setting) connects "
           "interfaceInstanceAtTop_other_setting";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop_mysig_out");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop_mysig_out not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .interfaceInstanceAtTop_mysig_out is a connection by name";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_mysig_out", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_mysig_out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .interfaceInstanceAtTop_mysig_out(interfaceInstanceAtTop_mysig_out) connects "
           "interfaceInstanceAtTop_mysig_out";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop_passThrough");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop_passThrough not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .interfaceInstanceAtTop_passThrough is a connection by name";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_passThrough", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_passThrough' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .interfaceInstanceAtTop_passThrough(interfaceInstanceAtTop_passThrough) connects "
           "interfaceInstanceAtTop_passThrough";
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
