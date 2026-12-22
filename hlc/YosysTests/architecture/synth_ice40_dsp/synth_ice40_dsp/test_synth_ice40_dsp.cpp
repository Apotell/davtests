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

// Tests for tests/YosysTests/architecture/synth_ice40_dsp
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: two parameterized multipliers built from generate ifs, each file with a module __test.
// Source under test: tests/YosysTests/architecture/synth_ice40_dsp/mul_16_16_keepABP_.v (29 lines),
// tests/YosysTests/architecture/synth_ice40_dsp/mul_32_32_keepB_.v (29 lines); the lines checked are quoted
// with each test.
// Checked:
//   - 3.13: mul_32_32_keepB_.v line 25 defines __test again (also in mul_16_16_keepABP_.v):
//     CompMultiplyDefinedDesignUnit, at __test
//   - 6.20.2: the parameters AW, BW, AREG, BREG, PREG of both multipliers and their defaults
//   - 23.2.2: the ports of mul_16_16_keepABP_ in list order
//   - 6.5, 6.9.1: A and B are nets, P, Ar and Br variables, with the widths their parameters give
//   - 5.12: (* top *) belongs to each multiplier, (* keep *) to the declaration it precedes
//   - 27.5: the generate region holds three generate ifs, on AREG, BREG and PREG
// Not checked:
//   - The module __test: each source file is a separate input to the original flow and carries its own __test;
//     compiled together they define it twice, and no check depends on which definition is kept

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/attribute.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestsSynthIce40DspTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "synth_ice40_dsp.hlc"}); }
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

// 3.13: mul_32_32_keepB_.v line 25, 'module __test ;' -- __test is also defined in mul_16_16_keepABP_.v.
TEST_F(YosysTestsSynthIce40DspTest, ReportsCompMultiplyDefinedDesignUnit) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("__test"), 25, 1), nullptr)
      << "3.13: the module __test is defined more than once";
}

// 6.20.2: mul_16_16_keepABP_.v line 2, '#(parameter AW=16, BW=16, AREG=1, BREG=1, PREG=1)'
TEST_F(YosysTestsSynthIce40DspTest, Mul16Parameters) {
  const hldb::Module *const module = getModule("mul_16_16_keepABP_");
  ASSERT_NE(module, nullptr) << "module 'mul_16_16_keepABP_' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"AW", "16"}, {"BW", "16"}, {"AREG", "1"}, {"BREG", "1"}, {"PREG", "1"},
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

// 6.20.2: mul_32_32_keepB_.v line 2, '#(parameter AW=32, BW=32, AREG=1, BREG=1, PREG=0)'
TEST_F(YosysTestsSynthIce40DspTest, Mul32Parameters) {
  const hldb::Module *const module = getModule("mul_32_32_keepB_");
  ASSERT_NE(module, nullptr) << "module 'mul_32_32_keepB_' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"AW", "32"}, {"BW", "32"}, {"AREG", "1"}, {"BREG", "1"}, {"PREG", "0"},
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

// 23.2.2: mul_16_16_keepABP_.v line 2, '(input clk, CEA, CEB, CEP, input [AW-1:0] A, input [BW-1:0] B,
// (* keep *) output reg [AW+BW-1:0] P)'
TEST_F(YosysTestsSynthIce40DspTest, Mul16Ports) {
  const hldb::Module *const module = getModule("mul_16_16_keepABP_");
  ASSERT_NE(module, nullptr) << "module 'mul_16_16_keepABP_' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput}, {"CEA", vpiInput}, {"CEB", vpiInput}, {"CEP", vpiInput},
      {"A", vpiInput},   {"B", vpiInput},   {"P", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 7u) << "23.2.2: 7 ports";
  for (size_t i = 0; i < 7u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.9.1: mul_16_16_keepABP_.v lines 2-4 -- [AW-1:0], [BW-1:0] and [AW+BW-1:0] with AW=BW=16.
TEST_F(YosysTestsSynthIce40DspTest, Mul16Widths) {
  const hldb::Module *const module = getModule("mul_16_16_keepABP_");
  ASSERT_NE(module, nullptr) << "module 'mul_16_16_keepABP_' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("A", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'A' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 16u) << "6.9.1: A is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("A", module->getVariables()), nullptr)
        << "6.5: A is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("B", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'B' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 16u) << "6.9.1: B is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("B", module->getVariables()), nullptr)
        << "6.5: B is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("P", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'P' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: P is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("P", module->getNets()), nullptr) << "6.5: P is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("Ar", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'Ar' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 16u) << "6.9.1: Ar is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("Ar", module->getNets()), nullptr) << "6.5: Ar is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("Br", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'Br' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 16u) << "6.9.1: Br is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("Br", module->getNets()), nullptr) << "6.5: Br is a variable, not a net";
  }
}

// 6.9.1: mul_32_32_keepB_.v lines 2-4 -- [AW-1:0], [BW-1:0] and [AW+BW-1:0] with AW=BW=32.
TEST_F(YosysTestsSynthIce40DspTest, Mul32Widths) {
  const hldb::Module *const module = getModule("mul_32_32_keepB_");
  ASSERT_NE(module, nullptr) << "module 'mul_32_32_keepB_' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("A", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'A' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 32u) << "6.9.1: A is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("A", module->getVariables()), nullptr)
        << "6.5: A is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("B", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'B' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 32u) << "6.9.1: B is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("B", module->getVariables()), nullptr)
        << "6.5: B is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("P", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'P' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 64u) << "6.9.1: P is 64 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("P", module->getNets()), nullptr) << "6.5: P is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("Ar", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'Ar' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: Ar is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("Ar", module->getNets()), nullptr) << "6.5: Ar is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("Br", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'Br' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: Br is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("Br", module->getNets()), nullptr) << "6.5: Br is a variable, not a net";
  }
}

// 5.12: line 1, '(* top *)' before each module; '(* keep *) output reg ... P' and '(* keep *) reg ... Ar;'
// -- an attribute belongs to the declaration it precedes; Ar of mul_32_32_keepB_ has none (line 3).
TEST_F(YosysTestsSynthIce40DspTest, Attributes) {
  {
    const hldb::Module *const module = getModule("mul_16_16_keepABP_");
    ASSERT_NE(module, nullptr) << "23.2: module 'mul_16_16_keepABP_' not found";
    EXPECT_NE(hldb::findByName<hldb::Attribute>("top", module->getAttributes()), nullptr)
        << "5.12: (* top *) is attached to mul_16_16_keepABP_";
  }
  {
    const hldb::Module *const module = getModule("mul_16_16_keepABP_");
    ASSERT_NE(module, nullptr) << "23.2: module 'mul_16_16_keepABP_' not found";
    const hldb::Port *const object = hldb::findByName<hldb::Port>("P", module->getPorts());
    ASSERT_NE(object, nullptr) << "'P' not found";
    EXPECT_NE(hldb::findByName<hldb::Attribute>("keep", object->getAttributes()), nullptr)
        << "5.12: (* keep *) is attached to P";
  }
  {
    const hldb::Module *const module = getModule("mul_16_16_keepABP_");
    ASSERT_NE(module, nullptr) << "23.2: module 'mul_16_16_keepABP_' not found";
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("Ar", module->getVariables());
    ASSERT_NE(object, nullptr) << "'Ar' not found";
    EXPECT_NE(hldb::findByName<hldb::Attribute>("keep", object->getAttributes()), nullptr)
        << "5.12: (* keep *) is attached to Ar";
  }
  {
    const hldb::Module *const module = getModule("mul_16_16_keepABP_");
    ASSERT_NE(module, nullptr) << "23.2: module 'mul_16_16_keepABP_' not found";
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("Br", module->getVariables());
    ASSERT_NE(object, nullptr) << "'Br' not found";
    EXPECT_NE(hldb::findByName<hldb::Attribute>("keep", object->getAttributes()), nullptr)
        << "5.12: (* keep *) is attached to Br";
  }
  {
    const hldb::Module *const module = getModule("mul_32_32_keepB_");
    ASSERT_NE(module, nullptr) << "23.2: module 'mul_32_32_keepB_' not found";
    EXPECT_NE(hldb::findByName<hldb::Attribute>("top", module->getAttributes()), nullptr)
        << "5.12: (* top *) is attached to mul_32_32_keepB_";
  }
  {
    const hldb::Module *const module = getModule("mul_32_32_keepB_");
    ASSERT_NE(module, nullptr) << "23.2: module 'mul_32_32_keepB_' not found";
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("Ar", module->getVariables());
    ASSERT_NE(object, nullptr) << "'Ar' not found";
    EXPECT_EQ(hldb::findByName<hldb::Attribute>("keep", object->getAttributes()), nullptr)
        << "5.12: Ar has no (* keep *)";
  }
  {
    const hldb::Module *const module = getModule("mul_32_32_keepB_");
    ASSERT_NE(module, nullptr) << "23.2: module 'mul_32_32_keepB_' not found";
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("Br", module->getVariables());
    ASSERT_NE(object, nullptr) << "'Br' not found";
    EXPECT_NE(hldb::findByName<hldb::Attribute>("keep", object->getAttributes()), nullptr)
        << "5.12: (* keep *) is attached to Br";
  }
}

// 27.5: mul_16_16_keepABP_.v lines 5-21, 'generate if (AREG) begin ... end else always @* Ar <= A;
// if (BREG) ... if (PREG) ... endgenerate'
TEST_F(YosysTestsSynthIce40DspTest, Mul16GenerateIfs) {
  const hldb::Module *const module = getModule("mul_16_16_keepABP_");
  ASSERT_NE(module, nullptr) << "23.2: module 'mul_16_16_keepABP_' not found";
  ASSERT_NE(module->getGenStmts(), nullptr) << "27.3: mul_16_16_keepABP_ has no generate region";
  ASSERT_EQ(module->getGenStmts()->size(), 1u) << "27.3: one generate region";
  ASSERT_EQ(module->getGenStmts()->at(0)->getAnyType(), hldb::AnyType::GenRegion) << "27.3: generate ... endgenerate";
  const hldb::GenRegion *const region = static_cast<const hldb::GenRegion *>(module->getGenStmts()->at(0));
  ASSERT_NE(region->getStmts(), nullptr) << "27.3: the generate region is empty";
  ASSERT_EQ(region->getStmts()->size(), 3u) << "27.3: the items of the generate region";
  const std::string_view conditions[] = {"AREG", "BREG", "PREG"};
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
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
