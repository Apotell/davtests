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

// A block end label that does not match its begin label (IEEE 1800-2023 Sec 9.3.4):
//
//   module a;
//   initial
//   begin : label1   // line 3
//   end: label2      // line 4
//   endmodule
//
// "If a label is specified after the end keyword, it shall match the name of the block" (Sec 9.3.4):
// - CompUnmatchedLabel for label1 at line 3, with the closing label at line 4.
//
// Source: tests/Yosys/errors/syntax_err06.v

#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/process_stmt.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysSyntaxErr06VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "syntax_err06.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("a", m_design->getAllModules()); }
};

TEST_F(YosysSyntaxErr06VTest, ReportsCompUnmatchedLabel) {
  // line 3: begin : label1
  // line 4: end: label2
  const Event *const event = findEvent(EventType::CompUnmatchedLabel, std::string_view("label1"), 3, 9);
  ASSERT_NE(event, nullptr) << "label1 at line 3";
  ASSERT_GE(event->getArguments().size(), 2u);
  EXPECT_EQ(event->getArguments()[1].m_line, 4u) << "the closing label is at line 4";
  EXPECT_EQ(event->getArguments()[1].m_column, 6u) << "the closing label is at line 4, column 6";
  EXPECT_EQ(event->getArguments()[1].m_value, std::string("label2")) << "9.3.4: the closing label is label2";
}

TEST_F(YosysSyntaxErr06VTest, InitialHoldsBlockLabel1) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'a' not found";
  ASSERT_NE(module->getProcesses(), nullptr);
  const hldb::Initial *initial = nullptr;
  for (const hldb::Process *const item : *module->getProcesses()) {
    if (item->getAnyType() == hldb::AnyType::Initial) initial = any_cast<hldb::Initial>(item);
  }
  ASSERT_NE(initial, nullptr) << "no initial procedure";
  const hldb::Begin *const block = initial->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr);
  EXPECT_EQ(block->getName(), std::string_view("label1"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
