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

// Tests for tests/YosysTests/architecture/synth_xilinx_dsp
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: signed multipliers, a multiply-accumulate, a streaming accumulator and a systolic FIR, each file with
// a module __test. Source under test: tests/YosysTests/architecture/synth_xilinx_dsp/macc_25s_18s__49bitaccum.v (31
// lines), tests/YosysTests/architecture/synth_xilinx_dsp/mul_25s_18s_keepABP_.v (29 lines),
// tests/YosysTests/architecture/synth_xilinx_dsp/mul_32_32_keepB_.v (29 lines),
// tests/YosysTests/architecture/synth_xilinx_dsp/ug901a.v (49 lines),
// tests/YosysTests/architecture/synth_xilinx_dsp/ug901b.v (106 lines); the lines checked are quoted with each
// test.
// Checked:
//   - 3.13: mul_25s_18s_keepABP_.v, mul_32_32_keepB_.v, ug901a.v and ug901b.v define __test again (first in
//     macc_25s_18s__49bitaccum.v): CompMultiplyDefinedDesignUnit, at __test
//   - 23.3.3.8: ug901b.v lines 27-28, the signed datain and shifterout of ug901b are connected to the unsigned
//     ports datain and dataout of sfir_shifter; the sign does not cross the hierarchy, and HLC warns:
//     SignedUnsignedPortConn, at datain and shifterout
//   - 6.20.2: the parameters of macc_25s_18s__49bitaccum, mul_25s_18s_keepABP_, ug901a and ug901b
//   - 6.8, 6.9.1: the widths and signedness of the ports and variables of macc_25s_18s__49bitaccum and ug901a
//   - 27.3, 27.5: the generate region of macc_25s_18s__49bitaccum: three generate ifs and an always procedure
//   - 23.2.2: the ports of sfir_even_symmetric_systolic_element in list order
//   - 23.3.2.1: shifter_inst0 connects sfir_shifter by position
//   - 5.12: the attributes of sfir_shifter and of its variable tmp
//   - 27.4: the generate for loop of ug901b (lines 30-51): the genvar I, its initialization, condition and
//     iteration, and its body, a generate if on I==0

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/attribute.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/gen_var.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestsSynthXilinxDspTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "synth_xilinx_dsp.hlc"}); }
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

// 3.13: 'module __test ;' at line 25 of mul_25s_18s_keepABP_.v and mul_32_32_keepB_.v, line 45 of
// ug901a.v and line 102 of ug901b.v -- __test is first defined in macc_25s_18s__49bitaccum.v.
TEST_F(YosysTestsSynthXilinxDspTest, ReportsCompMultiplyDefinedDesignUnit) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"__test", 25, 1},
      {"__test", 45, 1},
      {"__test", 102, 1},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, e.m_name, e.m_line, e.m_column), nullptr)
        << "3.13: the module " << e.m_name << " is defined more than once (line " << e.m_line << ")";
  }
}

// 23.3.3.8: ug901b.v lines 25-28, 'sfir_shifter #(dsize, nbtap) shifter_inst0 (clk, datain, shifterout);' --
// datain and shifterout are signed in ug901b, the ports datain and dataout of sfir_shifter unsigned
TEST_F(YosysTestsSynthXilinxDspTest, ReportsSignedUnsignedPortConn) {
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("datain"), 27, 2), nullptr)
      << "23.3.3.8: the signed datain of ug901b is connected to the unsigned port datain";
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("shifterout"), 28, 2), nullptr)
      << "23.3.3.8: the signed shifterout of ug901b is connected to the unsigned port dataout";
}

// 6.20.2: macc_25s_18s__49bitaccum.v line 2, '#(parameter AW=25, BW=18, AREG=0, BREG=0, MREG=0)'
TEST_F(YosysTestsSynthXilinxDspTest, MaccParameters) {
  const hldb::Module *const module = getModule("macc_25s_18s__49bitaccum");
  ASSERT_NE(module, nullptr) << "module 'macc_25s_18s__49bitaccum' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"AW", "25"}, {"BW", "18"}, {"AREG", "0"}, {"BREG", "0"}, {"MREG", "0"},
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

// 6.8, 6.9.1: macc_25s_18s__49bitaccum.v lines 2-5, 'input signed [AW-1:0] A', ...,
// 'output reg signed [49-1:0] P', 'reg signed [AW+BW-1:0] Mr;'
TEST_F(YosysTestsSynthXilinxDspTest, MaccDeclarations) {
  const hldb::Module *const module = getModule("macc_25s_18s__49bitaccum");
  ASSERT_NE(module, nullptr) << "23.2: module 'macc_25s_18s__49bitaccum' not found";
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("A", module->getNets());
    ASSERT_NE(object, nullptr) << "6.5: 'A' is not a net";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 25u) << "6.9.1: A is 25 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: A has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: A is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("B", module->getNets());
    ASSERT_NE(object, nullptr) << "6.5: 'B' is not a net";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 18u) << "6.9.1: B is 18 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: B has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: B is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("P", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'P' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 49u) << "6.9.1: P is 49 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: P has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: P is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("Ar", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'Ar' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 25u) << "6.9.1: Ar is 25 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: Ar has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: Ar is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("Br", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'Br' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 18u) << "6.9.1: Br is 18 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: Br has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: Br is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("Mr", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'Mr' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 43u) << "6.9.1: Mr is 43 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: Mr has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: Mr is signed";
  }
}

// 27.3, 27.5: macc_25s_18s__49bitaccum.v lines 6-23, 'generate if (AREG) ... if (BREG) ... if (MREG)
// ... always @(posedge clk) if (1) P <= P + Mr; endgenerate'
TEST_F(YosysTestsSynthXilinxDspTest, MaccGenerateRegion) {
  const hldb::Module *const module = getModule("macc_25s_18s__49bitaccum");
  ASSERT_NE(module, nullptr) << "23.2: module 'macc_25s_18s__49bitaccum' not found";
  ASSERT_NE(module->getGenStmts(), nullptr) << "27.3: macc_25s_18s__49bitaccum has no generate region";
  ASSERT_EQ(module->getGenStmts()->size(), 1u) << "27.3: one generate region";
  ASSERT_EQ(module->getGenStmts()->at(0)->getAnyType(), hldb::AnyType::GenRegion) << "27.3: generate ... endgenerate";
  const hldb::GenRegion *const region = static_cast<const hldb::GenRegion *>(module->getGenStmts()->at(0));
  ASSERT_NE(region->getStmts(), nullptr) << "27.3: the generate region is empty";
  ASSERT_EQ(region->getStmts()->size(), 4u) << "27.3: the items of the generate region";
  const std::string_view conditions[] = {"AREG", "BREG", "MREG"};
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Any *const stmt = region->getStmts()->at(i);
    ASSERT_EQ(stmt->getAnyType(), hldb::AnyType::GenIfElse) << "27.5: item " << i << " is a generate if with an else";
    const hldb::GenIfElse *const choice = static_cast<const hldb::GenIfElse *>(stmt);
    const hldb::RefObj *const condition = choice->getCondition<hldb::RefObj>();
    ASSERT_NE(condition, nullptr) << "27.5: the condition of item " << i << " is a name";
    EXPECT_EQ(condition->getName(), conditions[i]) << "27.5: the condition of item " << i;
    EXPECT_NE(hldb::getActual<hldb::Parameter>(condition), nullptr) << "27.5: " << conditions[i] << " is a parameter";
    EXPECT_NE(choice->getStmt(), nullptr) << "27.5: the if branch of item " << i;
    EXPECT_NE(choice->getElseStmt(), nullptr) << "27.5: the else branch of item " << i;
  }
  EXPECT_EQ(region->getStmts()->at(3)->getAnyType(), hldb::AnyType::Always)
      << "27.3: the last item of the region is an always procedure";
}

// 6.20.2: mul_25s_18s_keepABP_.v line 2, '#(parameter AW=25, BW=18, AREG=1, BREG=1, PREG=1)'
TEST_F(YosysTestsSynthXilinxDspTest, Mul25Parameters) {
  const hldb::Module *const module = getModule("mul_25s_18s_keepABP_");
  ASSERT_NE(module, nullptr) << "module 'mul_25s_18s_keepABP_' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"AW", "25"}, {"BW", "18"}, {"AREG", "1"}, {"BREG", "1"}, {"PREG", "1"},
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

// 6.20.2: ug901a.v line 8, '# (parameter SIZEIN = 16, SIZEOUT = 40)'
TEST_F(YosysTestsSynthXilinxDspTest, Ug901aParameters) {
  const hldb::Module *const module = getModule("ug901a");
  ASSERT_NE(module, nullptr) << "module 'ug901a' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"SIZEIN", "16"},
      {"SIZEOUT", "40"},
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

// 6.8, 6.9.1: ug901a.v lines 9-17, 'input signed [SIZEIN-1:0] a, b,', 'output signed [SIZEOUT-1:0]
// accum_out', 'reg signed [SIZEIN-1:0] a_reg, b_reg;', 'reg sload_reg;', ...
TEST_F(YosysTestsSynthXilinxDspTest, Ug901aDeclarations) {
  const hldb::Module *const module = getModule("ug901a");
  ASSERT_NE(module, nullptr) << "23.2: module 'ug901a' not found";
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("a", module->getNets());
    ASSERT_NE(object, nullptr) << "6.5: 'a' is not a net";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 16u) << "6.9.1: a is 16 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: a has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: a is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("b", module->getNets());
    ASSERT_NE(object, nullptr) << "6.5: 'b' is not a net";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 16u) << "6.9.1: b is 16 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: b has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: b is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("accum_out", module->getNets());
    ASSERT_NE(object, nullptr) << "6.5: 'accum_out' is not a net";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 40u) << "6.9.1: accum_out is 40 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: accum_out has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: accum_out is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("a_reg", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'a_reg' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 16u) << "6.9.1: a_reg is 16 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: a_reg has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: a_reg is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("b_reg", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'b_reg' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 16u) << "6.9.1: b_reg is 16 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: b_reg has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: b_reg is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("mult_reg", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'mult_reg' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 32u) << "6.9.1: mult_reg is 32 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: mult_reg has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: mult_reg is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("adder_out", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'adder_out' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 40u) << "6.9.1: adder_out is 40 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: adder_out has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: adder_out is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("old_result", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'old_result' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 40u) << "6.9.1: old_result is 40 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: old_result has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: old_result is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("sload_reg", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'sload_reg' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 1u) << "6.9.1: sload_reg is 1 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: sload_reg has no type";
    EXPECT_FALSE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: sload_reg is unsigned";
  }
}

// 6.20.2: ug901b.v line 7, '#(parameter nbtap = 4, dsize = 16, psize = 2*dsize)'
TEST_F(YosysTestsSynthXilinxDspTest, Ug901bParameters) {
  const hldb::Module *const module = getModule("ug901b");
  ASSERT_NE(module, nullptr) << "module 'ug901b' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"nbtap", "4"},
      {"dsize", "16"},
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

// 23.3.2.1: ug901b.v lines 25-28, 'sfir_shifter #(dsize, nbtap) shifter_inst0 (clk, datain,
// shifterout);'
TEST_F(YosysTestsSynthXilinxDspTest, Ug901bShifter) {
  const hldb::Module *const module = getModule("ug901b");
  ASSERT_NE(module, nullptr) << "module 'ug901b' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("shifter_inst0", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'shifter_inst0' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'shifter_inst0' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("sfir_shifter"))
      << "23.3.2: shifter_inst0 is an instance of sfir_shifter";
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.1: 3 connections by position";
  {
    // Connection by position 0: clk.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(0);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 0 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.1: position 0 connects clk";
  }
  {
    // Connection by position 1: datain.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(1);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 1 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("datain", module->getNets());
    ASSERT_NE(expected, nullptr) << "'datain' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.1: position 1 connects datain";
  }
  {
    // Connection by position 2: shifterout.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(2);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 2 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("shifterout", module->getNets());
    ASSERT_NE(expected, nullptr) << "'shifterout' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.1: position 2 connects shifterout";
  }
}

// 23.2.2: ug901b.v lines 73-79, '(input clk, input signed [dsize-1:0] coeffin, datain, datazin, input
// signed [2*dsize-1:0] cascin, output signed [dsize-1:0] cascdata, output reg signed ... cascout)'
TEST_F(YosysTestsSynthXilinxDspTest, SystolicElementPorts) {
  const hldb::Module *const module = getModule("sfir_even_symmetric_systolic_element");
  ASSERT_NE(module, nullptr) << "module 'sfir_even_symmetric_systolic_element' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},    {"coeffin", vpiInput},   {"datain", vpiInput},   {"datazin", vpiInput},
      {"cascin", vpiInput}, {"cascdata", vpiOutput}, {"cascout", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 7u) << "23.2.2: 7 ports";
  for (size_t i = 0; i < 7u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 5.12: ug901b.v lines 54-61, '(* gentb_skip *) (* dont_touch = "yes" *) module sfir_shifter' and
// '(* srl_style = "srl_register" *) reg [dsize-1:0] tmp [0:2*nbtap-1];'
TEST_F(YosysTestsSynthXilinxDspTest, ShifterAttributes) {
  {
    const hldb::Module *const module = getModule("sfir_shifter");
    ASSERT_NE(module, nullptr) << "23.2: module 'sfir_shifter' not found";
    EXPECT_NE(hldb::findByName<hldb::Attribute>("gentb_skip", module->getAttributes()), nullptr)
        << "5.12: (* gentb_skip *) is attached to sfir_shifter";
  }
  {
    const hldb::Module *const module = getModule("sfir_shifter");
    ASSERT_NE(module, nullptr) << "23.2: module 'sfir_shifter' not found";
    EXPECT_NE(hldb::findByName<hldb::Attribute>("dont_touch", module->getAttributes()), nullptr)
        << "5.12: (* dont_touch *) is attached to sfir_shifter";
  }
  {
    const hldb::Module *const module = getModule("sfir_shifter");
    ASSERT_NE(module, nullptr) << "23.2: module 'sfir_shifter' not found";
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("tmp", module->getVariables());
    ASSERT_NE(object, nullptr) << "'tmp' not found";
    EXPECT_NE(hldb::findByName<hldb::Attribute>("srl_style", object->getAttributes()), nullptr)
        << "5.12: (* srl_style *) is attached to tmp";
  }
}

// 27.4: ug901b.v lines 30-51, 'genvar I; for (I=0; I<nbtap; I=I+1) if (I==0) ... fte_inst0 ... else ... fte_inst'
TEST_F(YosysTestsSynthXilinxDspTest, Ug901bGenerateFor) {
  const hldb::Module *const module = getModule("ug901b");
  ASSERT_NE(module, nullptr) << "23.2: module 'ug901b' not found";
  ASSERT_NE(module->getGenStmts(), nullptr) << "27.3: ug901b has no generate region";
  ASSERT_EQ(module->getGenStmts()->size(), 1u) << "27.3: one generate region, lines 30-51";
  const hldb::GenRegion *const region = any_cast<hldb::GenRegion>(module->getGenStmts()->at(0));
  ASSERT_NE(region, nullptr) << "27.3: 'generate ... endgenerate'";
  // 27.3: a generate region is not a scope, so 'genvar I;' is declared in ug901b.
  const hldb::GenVar *const genvar = hldb::findByName<hldb::GenVar>("I", module->getGenVars());
  ASSERT_NE(genvar, nullptr) << "27.4: line 31, 'genvar I;' declares the genvar I in ug901b";
  ASSERT_NE(region->getStmts(), nullptr) << "27.3: the generate region is empty";
  const hldb::GenFor *loop = nullptr;
  for (const hldb::Any *const stmt : *region->getStmts()) {
    if (stmt->getAnyType() == hldb::AnyType::GenFor) loop = static_cast<const hldb::GenFor *>(stmt);
  }
  ASSERT_NE(loop, nullptr) << "27.4: line 32, the loop generate construct";
  ASSERT_NE(loop->getForInitStmts(), nullptr) << "27.4: 'I=0'";
  ASSERT_EQ(loop->getForInitStmts()->size(), 1u) << "27.4: one initialization, 'I=0'";
  const hldb::Assignment *const init = any_cast<hldb::Assignment>(loop->getForInitStmts()->at(0));
  ASSERT_NE(init, nullptr) << "27.4: the initialization 'I=0' is an assignment";
  EXPECT_EQ(hldb::getActual<hldb::GenVar>(init->getLhs()), genvar) << "27.4: the initialization assigns I";
  const hldb::Operation *const condition = loop->getCondition<hldb::Operation>();
  ASSERT_NE(condition, nullptr) << "27.4: the condition 'I<nbtap'";
  EXPECT_EQ(condition->getOpType(), vpiLtOp) << "11.4.4: '<'";
  ASSERT_NE(condition->getOperands(), nullptr);
  ASSERT_EQ(condition->getOperands()->size(), 2u) << "11.4.4: '<' has two operands";
  EXPECT_EQ(hldb::getActual<hldb::GenVar>(condition->getOperands()->at(0)), genvar) << "27.4: 'I' in 'I<nbtap'";
  EXPECT_NE(hldb::getActual<hldb::Parameter>(condition->getOperands()->at(1)), nullptr)
      << "6.20.2: 'nbtap' in 'I<nbtap' is the parameter of ug901b";
  ASSERT_NE(loop->getForIncStmts(), nullptr) << "27.4: 'I=I+1'";
  ASSERT_EQ(loop->getForIncStmts()->size(), 1u) << "27.4: one iteration assignment, 'I=I+1'";
  const hldb::Assignment *const inc = any_cast<hldb::Assignment>(loop->getForIncStmts()->at(0));
  ASSERT_NE(inc, nullptr) << "27.4: the iteration 'I=I+1' is an assignment";
  EXPECT_EQ(hldb::getActual<hldb::GenVar>(inc->getLhs()), genvar) << "27.4: the iteration assigns I";
  const hldb::Operation *const sum = inc->getRhs<hldb::Operation>();
  ASSERT_NE(sum, nullptr) << "27.4: the value 'I+1'";
  EXPECT_EQ(sum->getOpType(), vpiAddOp) << "11.4.3: '+'";
  // 27.4: the body of a loop generate construct is a generate block, here unnamed (27.6).
  const hldb::GenBlock *const body = loop->getStmt<hldb::GenBlock>();
  ASSERT_NE(body, nullptr) << "27.4: lines 33-50, the body of the loop is a generate block";
  ASSERT_NE(body->getGenStmts(), nullptr) << "27.5: lines 33-50, the body holds a generate if";
  ASSERT_EQ(body->getGenStmts()->size(), 1u) << "27.5: the body holds one generate if";
  const hldb::GenIfElse *const choice = any_cast<hldb::GenIfElse>(body->getGenStmts()->at(0));
  ASSERT_NE(choice, nullptr) << "27.5: line 33, 'if (I==0) ... else ...'";
  const hldb::Operation *const test = choice->getCondition<hldb::Operation>();
  ASSERT_NE(test, nullptr) << "27.5: the condition 'I==0'";
  EXPECT_EQ(test->getOpType(), vpiEqOp) << "11.4.5: '=='";
  EXPECT_NE(choice->getStmt(), nullptr) << "27.5: lines 34-41, the instance fte_inst0";
  EXPECT_NE(choice->getElseStmt(), nullptr) << "27.5: lines 43-50, the instance fte_inst";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
