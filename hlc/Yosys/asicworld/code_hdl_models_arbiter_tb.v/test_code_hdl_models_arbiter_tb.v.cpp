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

// A testbench of the arbiter, connected by position (IEEE 1800-2023 Sec 23.3.2):
//
//   `define outfile "fake.log"
//   module testbench ();
//     reg clk = 0; reg rst = 1; reg req3 = 0; ... reg req0 = 0;   // lines 5-10
//     wire gnt3; ... wire gnt0;                                    // lines 11-14
//     integer file;
//     arbiter U (clk, rst, req3, req2, req1, req0, gnt3, gnt2, gnt1, gnt0);   // lines 49-60
//
// The definition of arbiter (code_hdl_models_arbiter.v) is compiled with the testbench, so U is an
// instance of module arbiter, and its connections bind by position to the ports of arbiter, in the order
// of its port list (Sec 23.3.2.1):
//   module arbiter (clk, rst, req3, req2, req1, req0, gnt3, gnt2, gnt1, gnt0);
//
// Source: tests/Yosys/asicworld/code_hdl_models_arbiter_tb.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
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

#include <gtest/gtest.h>

namespace hlc {

class YosysArbiterTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "code_hdl_models_arbiter_tb.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("testbench", m_design->getAllModules());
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
  // The variable 'name' of 'module' is declared with the initializer 'value'.
  static void expectInitializer(const hldb::Module *module, std::string_view name, std::string_view value) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '" << name << "' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << name << " has no constant initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view(value)) << name;
  }
};

TEST_F(YosysArbiterTbVTest, VariableInitializers) {
  // lines 5-10
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  expectInitializer(top, "clk", "0");
  expectInitializer(top, "rst", "1");
  expectInitializer(top, "req3", "0");
  expectInitializer(top, "req2", "0");
  expectInitializer(top, "req1", "0");
  expectInitializer(top, "req0", "0");
}

TEST_F(YosysArbiterTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  expectWire(top, "gnt3", 1);
  expectWire(top, "gnt2", 1);
  expectWire(top, "gnt1", 1);
  expectWire(top, "gnt0", 1);
  expectVariable(top, "clk", 1);
  expectVariable(top, "rst", 1);
  expectVariable(top, "req3", 1);
  expectVariable(top, "req2", 1);
  expectVariable(top, "req1", 1);
  expectVariable(top, "req0", 1);
  expectVariable(top, "file", 32, hldb::AnyType::IntegerTypespec);
}

// Sec 23.3.2 / 23.3.2.1: lines 49-60, 'arbiter U (clk, rst, ..., gnt0);' -- U is an instance of module
// arbiter, and the i-th connection binds to the i-th port of arbiter.
TEST_F(YosysArbiterTbVTest, InstanceU) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Module *const arbiter = hldb::findByDefName<hldb::Module>("arbiter", m_design->getAllModules());
  ASSERT_NE(arbiter, nullptr) << "module 'arbiter' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("U", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'U' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: U shall be an instance of a module";
  EXPECT_EQ(type->getDefName(), std::string_view("arbiter"));
  EXPECT_EQ(type->getModule(), arbiter) << "23.3.2: U is an instance of arbiter";
  ASSERT_NE(arbiter->getPorts(), nullptr);
  ASSERT_EQ(arbiter->getPorts()->size(), 10u) << "arbiter has ten ports";
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 10u);
  // The actuals, in the order of the port list; the first six are variables, the last four nets.
  const std::string_view actuals[] = {"clk", "rst", "req3", "req2", "req1", "req0", "gnt3", "gnt2", "gnt1", "gnt0"};
  for (size_t i = 0; i < 10; ++i) {
    const hldb::NamedArgument *const argument = instance->getArguments()->at(i);
    EXPECT_FALSE(argument->getConnByName()) << "position " << i;
    EXPECT_EQ(hldb::getActual<hldb::Port>(argument->getLowConn()), arbiter->getPorts()->at(i))
        << "23.3.2.1: connection " << i << " binds to port " << i << " of arbiter";
    if (i < 6) {
      const hldb::Variable *const expected = hldb::findByName<hldb::Variable>(actuals[i], top->getVariables());
      ASSERT_NE(expected, nullptr) << "'" << actuals[i] << "' not declared";
      EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << "position " << i;
    } else {
      const hldb::Net *const expected = hldb::findByName<hldb::Net>(actuals[i], top->getNets());
      ASSERT_NE(expected, nullptr) << "'" << actuals[i] << "' not declared";
      EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "position " << i;
    }
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
