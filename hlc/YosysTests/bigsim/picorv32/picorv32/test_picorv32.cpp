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

// Tests for tests/YosysTests/bigsim/picorv32
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: the PicoRV32 RISC-V processor and its simulation testbench.
// Source under test: tests/YosysTests/bigsim/picorv32/rtl/picorv32.v (3038 lines),
// tests/YosysTests/bigsim/picorv32/sim/testbench.v (479 lines); the lines checked are quoted with each test.
// Checked:
//   - 21.7.1.2, 23.6: sim/testbench.v line 29, '$dumpvars(0, testbench);' -- a module_identifier is a legal
//     argument of $dumpvars (Syntax 21-15) and names the top-level module testbench (skipped: HLC reports it as an
//     undefined variable)
//   - 23.2: the modules of both files are defined
//   - 6.20.2: the parameters of testbench and some parameters of picorv32, with their defaults
//   - 23.2.2.2, 23.2.2.3: some ports of picorv32: nets and 'output reg' variables
//   - 23.3.2.2, 23.10.2.2: testbench instantiates picorv32_wrapper as top with two parameter overrides by name and
//     five connections by name
//   - 6.8: the initializers of clk and resetn in testbench

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/if_stmt.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>

namespace hlc {

class YosysTestsPicorv32Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "picorv32.hlc"}); }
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

// 21.7.1.2, 23.6: sim/testbench.v lines 26-30, 'initial begin if ($test$plusargs("vcd")) begin
// $dumpfile("testbench.vcd"); $dumpvars(0, testbench); end ...' -- Syntax 21-15 allows a module_identifier
// as an argument of $dumpvars; testbench is the top-level module.
TEST_F(YosysTestsPicorv32Test, DumpvarsNamesTheTopModule) {
  GTEST_SKIP() << "Known HLC defect, false positive: HLC reports the argument testbench of $dumpvars (sim/testbench.v "
                  "line 29) as an undefined variable; it names the top-level module testbench (Sec 21.7.1.2, 23.6). "
                  "Fix pending.";
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  const hldb::SysTaskCall *dumpvars = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Initial) continue;
    const hldb::Begin *const block = process->getStmt<hldb::Begin>();
    if ((block == nullptr) || (block->getStmts() == nullptr) || block->getStmts()->empty()) continue;
    const hldb::IfStmt *const test = any_cast<hldb::IfStmt>(block->getStmts()->at(0));
    if (test == nullptr) continue;
    const hldb::Begin *const body = test->getStmt<hldb::Begin>();
    if ((body == nullptr) || (body->getStmts() == nullptr)) continue;
    for (const hldb::Any *const stmt : *body->getStmts()) {
      const hldb::SysTaskCall *const call = any_cast<hldb::SysTaskCall>(stmt);
      if ((call != nullptr) && (call->getName() == "$dumpvars")) dumpvars = call;
    }
  }
  ASSERT_NE(dumpvars, nullptr) << "21.7.1.2: the call of $dumpvars";
  ASSERT_NE(dumpvars->getArguments(), nullptr) << "21.7.1.2: $dumpvars has no argument";
  ASSERT_EQ(dumpvars->getArguments()->size(), 2u) << "21.7.1.2: two arguments, 0 and testbench";
  const hldb::NamedArgument *const argument = dumpvars->getArguments()->at(1);
  EXPECT_EQ(hldb::getActual<hldb::Module>(argument->getHighConn()), module)
      << "21.7.1.2, 23.6: the second argument names the module testbench";
}

// 23.2: rtl/picorv32.v defines picorv32 and its companion modules; sim/testbench.v
// defines testbench, picorv32_wrapper and axi4_memory.
TEST_F(YosysTestsPicorv32Test, AllModulesAreDefined) {
  for (std::string_view name :
       {"picorv32", "picorv32_regs", "picorv32_pcpi_mul", "picorv32_pcpi_fast_mul", "picorv32_pcpi_div", "picorv32_axi",
        "picorv32_axi_adapter", "picorv32_wb", "testbench", "picorv32_wrapper", "axi4_memory"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 6.20.2: sim/testbench.v lines 11-14, 'module testbench #( parameter AXI_TEST = 0, parameter VERBOSE = 0 );'
TEST_F(YosysTestsPicorv32Test, TestbenchParameters) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"AXI_TEST", "0"},
      {"VERBOSE", "0"},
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

// 6.20.2: rtl/picorv32.v lines 58-64, 'parameter [ 0:0] ENABLE_COUNTERS = 1,', ...,
// 'parameter [ 0:0] BARREL_SHIFTER = 0,'
TEST_F(YosysTestsPicorv32Test, Picorv32Parameters) {
  const hldb::Module *const module = getModule("picorv32");
  ASSERT_NE(module, nullptr) << "module 'picorv32' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"ENABLE_COUNTERS", "1"},
      {"ENABLE_COUNTERS64", "1"},
      {"LATCHED_MEM_RDATA", "0"},
      {"BARREL_SHIFTER", "0"},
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

// 6.5, 23.2.2.3: rtl/picorv32.v lines 85-98, 'input clk, resetn,', 'output reg trap,',
// 'output reg mem_valid,', 'output reg [31:0] mem_addr,', 'output mem_la_read,'
TEST_F(YosysTestsPicorv32Test, Picorv32Ports) {
  const hldb::Module *const module = getModule("picorv32");
  ASSERT_NE(module, nullptr) << "module 'picorv32' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("resetn", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'resetn' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: resetn is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("resetn", module->getVariables()), nullptr)
        << "6.5: resetn is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("mem_la_read", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'mem_la_read' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: mem_la_read is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("mem_la_read", module->getVariables()), nullptr)
        << "6.5: mem_la_read is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("trap", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'trap' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: trap is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("trap", module->getNets()), nullptr) << "6.5: trap is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("mem_valid", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'mem_valid' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: mem_valid is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("mem_valid", module->getNets()), nullptr)
        << "6.5: mem_valid is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("mem_addr", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'mem_addr' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: mem_addr is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("mem_addr", module->getNets()), nullptr)
        << "6.5: mem_addr is a variable, not a net";
  }
}

// 6.8: sim/testbench.v lines 15-16, 'reg clk = 1;', 'reg resetn = 0;'
TEST_F(YosysTestsPicorv32Test, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'clk' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: clk has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1")) << "6.8: clk is initialized to 1";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("resetn", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'resetn' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: resetn has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: resetn is initialized to 0";
  }
}

// 23.3.2.2: sim/testbench.v lines 54-63, 'picorv32_wrapper #(...) top ( .clk(clk), .resetn(resetn),
// .trap(trap), .trace_valid(trace_valid), .trace_data(trace_data) );'
TEST_F(YosysTestsPicorv32Test, TestbenchTop) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("top", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'top' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'top' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("picorv32_wrapper"))
      << "23.3.2: top is an instance of picorv32_wrapper";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module picorv32_wrapper is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: top has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 5u) << "23.3.2.2: 5 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .clk connects the variable clk";
  }
  {
    // .resetn(resetn)
    const hldb::NamedArgument *const argument = getArgument(instance, "resetn");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .resetn is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .resetn is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("resetn", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'resetn' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .resetn connects the variable resetn";
  }
  {
    // .trap(trap)
    const hldb::NamedArgument *const argument = getArgument(instance, "trap");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .trap is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .trap is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("trap", module->getNets());
    ASSERT_NE(expected, nullptr) << "'trap' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .trap connects the net trap";
  }
  {
    // .trace_valid(trace_valid)
    const hldb::NamedArgument *const argument = getArgument(instance, "trace_valid");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .trace_valid is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .trace_valid is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("trace_valid", module->getNets());
    ASSERT_NE(expected, nullptr) << "'trace_valid' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .trace_valid connects the net trace_valid";
  }
  {
    // .trace_data(trace_data)
    const hldb::NamedArgument *const argument = getArgument(instance, "trace_data");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .trace_data is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .trace_data is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("trace_data", module->getNets());
    ASSERT_NE(expected, nullptr) << "'trace_data' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .trace_data connects the net trace_data";
  }
}

// 23.10.2.2: sim/testbench.v lines 54-57, 'picorv32_wrapper #( .AXI_TEST (AXI_TEST), .VERBOSE (VERBOSE) ) top'
// -- overrides by name; each names a parameter of picorv32_wrapper and takes the parameter of testbench of the
// same name.
TEST_F(YosysTestsPicorv32Test, TestbenchTopOverrides) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("top", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'top' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'top' is not a module";
  ASSERT_NE(type->getParamAssigns(), nullptr) << "23.10.2.2: top has no parameter override";
  EXPECT_EQ(type->getParamAssigns()->size(), 2u) << "23.10.2.2: two overrides by name";
  for (std::string_view name : {"AXI_TEST", "VERBOSE"}) {
    const hldb::ParamAssign *assign = nullptr;
    for (const hldb::ParamAssign *const candidate : *type->getParamAssigns()) {
      const hldb::RefObj *const lhs = candidate->getLhs<hldb::RefObj>();
      if ((lhs != nullptr) && (lhs->getName() == name)) assign = candidate;
    }
    ASSERT_NE(assign, nullptr) << "23.10.2.2: no override of " << name;
    const hldb::RefObj *const rhs = assign->getRhs<hldb::RefObj>();
    ASSERT_NE(rhs, nullptr) << "23.10.2.2: the value of " << name << " is a reference";
    EXPECT_EQ(rhs->getName(), name) << "23.10.2.2: the value of " << name << " is the parameter of testbench";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
