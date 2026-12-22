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

// Memories in fifteen modules, two of which redeclare an ANSI port (IEEE 1800-2023 Sec 23.2.2.2):
//
//   module memtest06_sync(input clk, input rst, input [2:0] idx, input [7:0] din, output [7:0] dout);
//     (* gentb_constant=0 *) wire rst;       // line 141
//   module memtest06_async(input clk, input rst, input [2:0] idx, input [7:0] din, output [7:0] dout);
//     (* gentb_constant=0 *) wire rst;       // line 160
//
// A port declared in an ANSI list of ports shall not be declared again in the module (Sec 23.2.2.2):
// - CompIllegalPortRedeclaration and CompDuplicateDeclaration for rst at lines 141 and 160.
//
// Source: tests/Yosys/simple/memory.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/range.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysMemoryVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "memory.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(YosysMemoryVTest, ReportsCompIllegalPortRedeclaration) {
  // lines 141 and 160: (* gentb_constant=0 *) wire rst;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("rst"), 141, 33), nullptr)
      << "rst at line 141";
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("rst"), 141, 33), nullptr)
      << "rst at line 141";
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("rst"), 160, 33), nullptr)
      << "rst at line 160";
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("rst"), 160, 33), nullptr)
      << "rst at line 160";
}

TEST_F(YosysMemoryVTest, AllModulesAreDefined) {
  for (std::string_view name :
       {"memtest00", "memtest01", "memtest02", "memtest03", "memtest04", "memtest05", "memtest06_sync",
        "memtest06_async", "memtest07", "memtest08", "memtest09", "memtest10", "memtest11", "memtest12", "memtest13"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

TEST_F(YosysMemoryVTest, Memtest06SyncMemory) {
  // line 142: reg [7:0] test [0:7];
  const hldb::Module *const module = getModule("memtest06_sync");
  ASSERT_NE(module, nullptr);
  const hldb::Variable *const test = hldb::findByName<hldb::Variable>("test", module->getVariables());
  ASSERT_NE(test, nullptr) << "variable 'test' not found";
  const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(test);
  ASSERT_NE(array, nullptr) << "test is not an unpacked array";
  ASSERT_NE(array->getRange(), nullptr);
  const hldb::Constant *const left = array->getRange()->getLeftExpr<hldb::Constant>();
  ASSERT_NE(left, nullptr);
  EXPECT_EQ(left->getDecompile(), std::string_view("0"));
  const hldb::Constant *const right = array->getRange()->getRightExpr<hldb::Constant>();
  ASSERT_NE(right, nullptr);
  EXPECT_EQ(right->getDecompile(), std::string_view("7"));
  const hldb::Typespec *const element = hldb::getTypespec(array->getElemTypespec());
  ASSERT_NE(element, nullptr);
  EXPECT_EQ(hldb::getBitWidth(element).value_or(0), 8u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
