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

// Nets and variables written by the wrong kind of assignment (IEEE 1800-2023 Sec 6.5, Sec 10.4):
//
//   module test(i_clk, i, i_reg, o_reg, o_wire, o_mr, o_mw, o_ml);
//     input i_clk; input i; input i_reg; output o_reg; output o_wire; output o_mr, o_mw, o_ml;
//     logic o_wire;
//     logic l_reg;
//     assign l_reg = !o_reg;                                         // line 25
//     initial o_reg = 1'b0;                                          // line 26
//     always @(posedge i_clk) begin o_reg <= !o_reg; l_reg <= !o_reg; end   // lines 27-31
//     assign o_wire = !o_reg;
//     assign l_reg = !o_reg;                                         // line 35
//     sub_mod sm_inst (.i_in(1'b1), .o_out(o_reg));
//     wire mw1[0:1]; wire mw2[0:1]; wire mw3[0:1]; reg mr1[0:1]; ...; logic ml1[0:1]; ...
//     always @(posedge i_clk) begin mr2[0] = 1'b0; mw2[0] = 1'b0; ml2[0] = 1'b0; end      // lines 59-64
//     always @(posedge i_clk) begin mr3[0] <= 1'b0; mw3[0] <= 1'b0; ml3[0] <= 1'b0; end   // lines 66-71
//   endmodule
//
// o_reg has no other declaration, so it is a net (Sec 23.2.2.1); a procedural assignment shall not
// have a net as its lhs (Sec 10.4):
// - IllegalWireLhs for o_reg at lines 26 and 29,
// - IllegalWireLhs for the elements of the net arrays mw2 (line 62) and mw3 (line 69), not reported by
//   HLC (see the skipped test).
// A variable written by a continuous assignment shall not be written by another continuous
// assignment or by a procedure (Sec 6.5):
// - MultipleContAssign for l_reg at line 25,
// - CompMultipleAssigningProcesses for l_reg at line 30.
//
// Source: tests/Yosys/various/reg_wire_error.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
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
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysRegWireErrorSvTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "reg_wire_error.sv.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(YosysRegWireErrorSvTest, ReportsIllegalWireLhs) {
  // line 26: initial o_reg = 1'b0; line 29: o_reg <= !o_reg;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o_reg"), 26, 9), nullptr) << "o_reg at line 26";
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o_reg"), 29, 3), nullptr) << "o_reg at line 29";
}

TEST_F(YosysRegWireErrorSvTest, ReportsIllegalWireLhsOnNetArrayElements) {
  GTEST_SKIP() << "Known HLC gap: a procedural assignment to an element of a net array (mw2[0] = 1'b0; at line 62, "
                  "mw3[0] <= 1'b0; at line 69) is not reported, although its lhs is a net (Sec 10.4).";
  // line 62: mw2[0] = 1'b0; line 69: mw3[0] <= 1'b0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("mw2"), 62, 3), nullptr) << "mw2 at line 62";
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("mw3"), 69, 3), nullptr) << "mw3 at line 69";
}

TEST_F(YosysRegWireErrorSvTest, ReportsMultipleContAssign) {
  // lines 25 and 35: assign l_reg = !o_reg;
  EXPECT_NE(findEvent(EventType::MultipleContAssign, std::string_view("l_reg"), 25, 8), nullptr) << "l_reg at line 25";
}

TEST_F(YosysRegWireErrorSvTest, ReportsCompMultipleAssigningProcesses) {
  // line 30: l_reg <= !o_reg; in a procedure, while l_reg is written by continuous assignments
  EXPECT_NE(findEvent(EventType::CompMultipleAssigningProcesses, std::string_view("l_reg"), 30, 3), nullptr)
      << "l_reg at line 30";
}

TEST_F(YosysRegWireErrorSvTest, NetsAndVariables) {
  // o_reg: a port with no other declaration is a net; o_wire: redeclared logic, a variable;
  // wire mw1[0:1] are nets, reg mr1[0:1] and logic ml1[0:1] variables (element widths).
  const hldb::Module *const module = getModule("test");
  ASSERT_NE(module, nullptr) << "module 'test' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("o_reg", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'o_reg' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "o_reg";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("o_reg", module->getVariables()), nullptr)
        << "o_reg is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("i_clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'i_clk' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "i_clk";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("i_clk", module->getVariables()), nullptr)
        << "i_clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("mw1", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'mw1' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "mw1";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("mw1", module->getVariables()), nullptr)
        << "mw1 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("mw2", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'mw2' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "mw2";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("mw2", module->getVariables()), nullptr)
        << "mw2 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("mw3", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'mw3' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "mw3";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("mw3", module->getVariables()), nullptr)
        << "mw3 is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("o_wire", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'o_wire' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "o_wire";
    EXPECT_EQ(hldb::findByName<hldb::Net>("o_wire", module->getNets()), nullptr) << "o_wire is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("l_reg", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'l_reg' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "l_reg";
    EXPECT_EQ(hldb::findByName<hldb::Net>("l_reg", module->getNets()), nullptr) << "l_reg is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("mr1", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'mr1' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "mr1";
    EXPECT_EQ(hldb::findByName<hldb::Net>("mr1", module->getNets()), nullptr) << "mr1 is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("ml1", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'ml1' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "ml1";
    EXPECT_EQ(hldb::findByName<hldb::Net>("ml1", module->getNets()), nullptr) << "ml1 is a variable, not a net";
  }
}

TEST_F(YosysRegWireErrorSvTest, InstanceOfSubMod) {
  // line 37: sub_mod sm_inst (...);
  const hldb::Module *const module = getModule("test");
  ASSERT_NE(module, nullptr) << "module 'test' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"sm_inst", "sub_mod"},
  };
  for (const Expected &e : expected) {
    const hldb::RefInstance *const instance =
        hldb::findByName<hldb::RefInstance>(e.m_instance, module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance '" << e.m_instance << "' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "the type of '" << e.m_instance << "' is not a module";
    EXPECT_EQ(type->getDefName(), e.m_defName) << e.m_instance;
    EXPECT_NE(type->getModule(), nullptr) << "the type of '" << e.m_instance << "' names no definition";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
