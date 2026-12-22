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

// Two content-addressable memories, each file its own compilation unit (-fileunit; IEEE 1800-2023
// Sec 3.12.1).
//
// cam_bram_top.v and cam_srl_top.v both include priority_encoder.vh, so module priority_encoder is
// defined twice. Definition names are global across compilation units and shall not be defined twice
// (Sec 3.13):
// - CompMultiplyDefinedDesignUnit at priority_encoder.vh line 32, the second definition.
//
// cam_bram_top.v selects its implementation with a generate if (Sec 27.5):
//   generate
//     if (CAM_STYLE == "SRL") begin cam_srl #(...) cam_inst (...); end
//     else if (CAM_STYLE == "BRAM") begin cam_bram #(...) cam_inst (...); end
//   endgenerate
//
// Source: tests/YosysCam/cam_bram_top.v, tests/YosysCam/cam_srl_top.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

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

TEST_F(YosysCamTest, ReportsCompMultiplyDefinedDesignUnit) {
  // priority_encoder.vh line 32: module priority_encoder, included a second time.
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, 32, 1), nullptr) << "priority_encoder at line 32";
}

TEST_F(YosysCamTest, AllModulesAreDefined) {
  // the two top modules and the modules of the included files.
  for (std::string_view name : {"cam_bram_top", "cam_srl_top", "cam_bram", "cam_srl", "priority_encoder", "ram_dp"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

TEST_F(YosysCamTest, GenerateIfSelectsTheImplementation) {
  // generate if (CAM_STYLE == "SRL") ... else if (CAM_STYLE == "BRAM") ... endgenerate
  const hldb::Module *const module = getModule("cam_bram_top");
  ASSERT_NE(module, nullptr);
  // generate ... endgenerate is a generate region (Sec 27.3) holding the generate if.
  ASSERT_NE(module->getGenStmts(), nullptr);
  ASSERT_EQ(module->getGenStmts()->size(), 1u);
  ASSERT_EQ(module->getGenStmts()->at(0)->getAnyType(), hldb::AnyType::GenRegion);
  const hldb::GenRegion *const region = static_cast<const hldb::GenRegion *>(module->getGenStmts()->at(0));
  ASSERT_NE(region->getStmts(), nullptr);
  ASSERT_EQ(region->getStmts()->size(), 1u);
  const hldb::Any *const stmt = region->getStmts()->at(0);
  ASSERT_EQ(stmt->getAnyType(), hldb::AnyType::GenIfElse);
  const hldb::GenIfElse *const choice = static_cast<const hldb::GenIfElse *>(stmt);
  const hldb::Operation *const condition = choice->getCondition<hldb::Operation>();
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(condition->getOpType(), vpiEqOp);
  const hldb::RefInstance *const srl = getInstance(choice->getStmt(), "cam_inst");
  ASSERT_NE(srl, nullptr) << "cam_inst not found in the SRL branch";
  const hldb::ModuleTypespec *const srlType = hldb::getTypespec<hldb::ModuleTypespec>(srl);
  ASSERT_NE(srlType, nullptr);
  EXPECT_EQ(srlType->getDefName(), std::string_view("cam_srl"));
  ASSERT_NE(choice->getElseStmt(), nullptr);
  ASSERT_EQ(choice->getElseStmt()->getAnyType(), hldb::AnyType::GenIf) << "else if (...) is a generate if";
  const hldb::GenIf *const bram = static_cast<const hldb::GenIf *>(choice->getElseStmt());
  const hldb::RefInstance *const bramInst = getInstance(bram->getStmt(), "cam_inst");
  ASSERT_NE(bramInst, nullptr) << "cam_inst not found in the BRAM branch";
  const hldb::ModuleTypespec *const bramType = hldb::getTypespec<hldb::ModuleTypespec>(bramInst);
  ASSERT_NE(bramType, nullptr);
  EXPECT_EQ(bramType->getDefName(), std::string_view("cam_bram"));
}

TEST_F(YosysCamTest, ParametersOfCamBramTop) {
  // cam_bram_top.v lines 32-41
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
    EXPECT_FALSE(parameter->getLocalParam()) << e.m_name;
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << e.m_name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
