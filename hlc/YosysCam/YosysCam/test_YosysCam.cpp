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

// Tests for tests/YosysCam/cam_bram_top.v, tests/YosysCam/cam_srl_top.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: two content-addressable memories, each file its own compilation unit (-fileunit, 3.12.1).
// Source under test: tests/YosysCam/cam_bram_top.v and cam_srl_top.v, with their included files; the lines
// checked are quoted with each test.
// Checked:
//   - cam_bram_top.v and cam_srl_top.v both include priority_encoder.vh, so module priority_encoder is defined
//     twice; definition names are global across compilation units and shall not be defined twice (3.13):
//     CompMultiplyDefinedDesignUnit, at priority_encoder.vh line 32
//   - The six modules are defined
//   - cam_bram_top.v selects its implementation in a generate region (27.3) with a generate if on CAM_STYLE: the
//     SRL branch instantiates cam_srl, the 'else if' (BRAM) branch cam_bram (27.5)
//   - The parameters of cam_bram_top and their defaults (6.20.2)
// Not checked:
//   - The memories themselves, beyond the module definitions
//   - Which of the two definitions of priority_encoder is kept: the two tops are separate designs given in one
//     compilation, and no check depends on it

#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/ref_instance.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class YosysCamTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysCam.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  // The instance named 'name' in the generate block 'block'.
  static const hldb::RefInstance *getInstance(const hldb::Any *block, std::string_view name) {
    if ((block == nullptr) || (block->getAnyType() != hldb::AnyType::GenBlock)) return nullptr;
    return hldb::findByName<hldb::RefInstance>(name, static_cast<const hldb::GenBlock *>(block)->getRefInstances());
  }
};

// 3.13: priority_encoder.vh line 32, 'module priority_encoder', included a second time.
TEST_F(YosysCamTest, ReportsCompMultiplyDefinedDesignUnit) {
  // The name reported may carry the definition's parameters ("priority_encoder #(...)"), so only its definition
  // name is matched.
  bool found = false;
  for (const Event *const event : findEvents(EventType::CompMultiplyDefinedDesignUnit, 32, 1)) {
    const std::vector<EventArg> &arguments = event->getArguments();
    if (!arguments.empty() && (std::string_view(arguments.front().m_value).substr(0, 16) == "priority_encoder")) {
      found = true;
    }
  }
  EXPECT_TRUE(found) << "3.13: the module priority_encoder is defined twice";
}

// 23.2: the two top modules and the modules of the included files.
TEST_F(YosysCamTest, AllModulesAreDefined) {
  for (std::string_view name : {"cam_bram_top", "cam_srl_top", "cam_bram", "cam_srl", "priority_encoder", "ram_dp"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 27.5: cam_bram_top.v, 'generate if (CAM_STYLE == "SRL") ... else if (CAM_STYLE == "BRAM") ... endgenerate'
TEST_F(YosysCamTest, GenerateIfSelectsTheImplementation) {
  const hldb::Module *const module = getModule("cam_bram_top");
  ASSERT_NE(module, nullptr) << "module 'cam_bram_top' not found";
  // generate ... endgenerate is a generate region (Sec 27.3) holding the generate if.
  ASSERT_NE(module->getGenStmts(), nullptr);
  ASSERT_EQ(module->getGenStmts()->size(), 1u) << "27.3: one generate region";
  ASSERT_EQ(module->getGenStmts()->at(0)->getAnyType(), hldb::AnyType::GenRegion) << "27.3: generate ... endgenerate";
  const hldb::GenRegion *const region = static_cast<const hldb::GenRegion *>(module->getGenStmts()->at(0));
  ASSERT_NE(region->getStmts(), nullptr);
  ASSERT_EQ(region->getStmts()->size(), 1u) << "27.3: the region holds the generate if";
  const hldb::Any *const stmt = region->getStmts()->at(0);
  ASSERT_EQ(stmt->getAnyType(), hldb::AnyType::GenIfElse) << "27.5: a generate if with an else";
  const hldb::GenIfElse *const choice = static_cast<const hldb::GenIfElse *>(stmt);
  const hldb::Operation *const condition = choice->getCondition<hldb::Operation>();
  ASSERT_NE(condition, nullptr) << "27.5: the condition is CAM_STYLE == \"SRL\"";
  EXPECT_EQ(condition->getOpType(), vpiEqOp) << "11.4.5: == is the equality operator";
  const hldb::RefInstance *const srl = getInstance(choice->getStmt(), "cam_inst");
  ASSERT_NE(srl, nullptr) << "cam_inst not found in the SRL branch";
  const hldb::ModuleTypespec *const srlType = hldb::getTypespec<hldb::ModuleTypespec>(srl);
  ASSERT_NE(srlType, nullptr);
  EXPECT_EQ(srlType->getDefName(), std::string_view("cam_srl")) << "27.5: the SRL branch instantiates cam_srl";
  ASSERT_NE(choice->getElseStmt(), nullptr);
  ASSERT_EQ(choice->getElseStmt()->getAnyType(), hldb::AnyType::GenIf) << "else if (...) is a generate if";
  const hldb::GenIf *const bram = static_cast<const hldb::GenIf *>(choice->getElseStmt());
  const hldb::RefInstance *const bramInst = getInstance(bram->getStmt(), "cam_inst");
  ASSERT_NE(bramInst, nullptr) << "cam_inst not found in the BRAM branch";
  const hldb::ModuleTypespec *const bramType = hldb::getTypespec<hldb::ModuleTypespec>(bramInst);
  ASSERT_NE(bramType, nullptr);
  EXPECT_EQ(bramType->getDefName(), std::string_view("cam_bram")) << "27.5: the BRAM branch instantiates cam_bram";
}

// 6.20.2: cam_bram_top.v lines 32-41, the parameters and their defaults.
TEST_F(YosysCamTest, ParametersOfCamBramTop) {
  const hldb::Module *const module = getModule("cam_bram_top");
  ASSERT_NE(module, nullptr) << "module 'cam_bram_top' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"DATA_WIDTH", "64"},
      {"ADDR_WIDTH", "5"},
      {"CAM_STYLE", "\"BRAM\""},
      {"SLICE_WIDTH", "4"},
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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
