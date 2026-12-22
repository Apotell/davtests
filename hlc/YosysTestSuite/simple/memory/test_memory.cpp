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

// Tests for tests/YosysTestSuite/simple/memory.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: memories in fifteen modules, two of which redeclare an ANSI port.
// Source under test: tests/YosysTestSuite/simple/memory.v (309 lines); the lines checked are quoted with each test.
// Checked:
//   - '(* gentb_constant=0 *) wire rst;' (lines 141 and 160) declares again the port rst of the ANSI list of ports
//     of memtest06_sync and memtest06_async, which is an error (23.2.2.2): CompIllegalPortRedeclaration and
//     CompDuplicateDeclaration, at rst
//   - The fifteen modules memtest00 to memtest13 are defined
//   - 'reg [7:0] test [0:7];' (line 142) is an unpacked array [0:7] of 8-bit elements (7.4.2)
// Not checked:
//   - The other memories and the procedures that read and write them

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

namespace hlc {

class YosysTestSuiteMemoryVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "memory.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 23.2.2.2: lines 141 and 160, '(* gentb_constant=0 *) wire rst;' redeclares the ANSI port rst.
TEST_F(YosysTestSuiteMemoryVTest, ReportsCompIllegalPortRedeclaration) {
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("rst"), 141, 33), nullptr)
      << "23.2.2.2: rst (line 141) is declared in the ANSI list of ports and shall not be declared again";
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("rst"), 141, 33), nullptr)
      << "3.13: rst (line 141) is declared twice in the module";
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("rst"), 160, 33), nullptr)
      << "23.2.2.2: rst (line 160) is declared in the ANSI list of ports and shall not be declared again";
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("rst"), 160, 33), nullptr)
      << "3.13: rst (line 160) is declared twice in the module";
}

// 23.2: each 'module ... endmodule' of the file defines a module.
TEST_F(YosysTestSuiteMemoryVTest, AllModulesAreDefined) {
  for (std::string_view name :
       {"memtest00", "memtest01", "memtest02", "memtest03", "memtest04", "memtest05", "memtest06_sync",
        "memtest06_async", "memtest07", "memtest08", "memtest09", "memtest10", "memtest11", "memtest12", "memtest13"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 7.4.2: line 142, 'reg [7:0] test [0:7];' -- an unpacked array of eight 8-bit elements.
TEST_F(YosysTestSuiteMemoryVTest, Memtest06SyncMemory) {
  const hldb::Module *const module = getModule("memtest06_sync");
  ASSERT_NE(module, nullptr) << "module 'memtest06_sync' not found";
  const hldb::Variable *const test = hldb::findByName<hldb::Variable>("test", module->getVariables());
  ASSERT_NE(test, nullptr) << "variable 'test' not found";
  const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(test);
  ASSERT_NE(array, nullptr) << "7.4.2: test has an unpacked dimension, so it is an unpacked array";
  ASSERT_NE(array->getRange(), nullptr);
  const hldb::Constant *const left = array->getRange()->getLeftExpr<hldb::Constant>();
  ASSERT_NE(left, nullptr);
  EXPECT_EQ(left->getDecompile(), std::string_view("0")) << "7.4.2: the unpacked dimension is [0:7]";
  const hldb::Constant *const right = array->getRange()->getRightExpr<hldb::Constant>();
  ASSERT_NE(right, nullptr);
  EXPECT_EQ(right->getDecompile(), std::string_view("7")) << "7.4.2: the unpacked dimension is [0:7]";
  const hldb::Typespec *const element = hldb::getTypespec(array->getElemTypespec());
  ASSERT_NE(element, nullptr);
  EXPECT_EQ(hldb::getBitWidth(element).value_or(0), 8u) << "7.4.1: each element is reg [7:0]";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
