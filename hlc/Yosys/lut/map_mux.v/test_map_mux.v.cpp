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

// Port declarations in a module whose list of ports is empty (IEEE 1800-2023 Sec 23.2.2.1):
//
//   module top();
//       input a, b, s;
//       output y;
//       assign y = s?a:b;
//   endmodule
//
// A port declaration of a module declared with a list of ports shall name a port of that list
// (Sec 23.2.2.1); the list of top is empty:
// - CompPortDeclarationNotInPortList for a, b, s, y.
// HLC also reports the names used in the continuous assignment as undefined, since it drops a port
// declaration that names no port; that follows from the errors above and is not checked here.
//
// Source: tests/Yosys/lut/map_mux.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysMapMuxVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "map_mux.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

TEST_F(YosysMapMuxVTest, ReportsCompPortDeclarationNotInPortList) {
  // lines 2-3
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("a"), 2, 11), nullptr)
      << "a at line 2";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("b"), 2, 14), nullptr)
      << "b at line 2";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("s"), 2, 17), nullptr)
      << "s at line 2";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("y"), 3, 12), nullptr)
      << "y at line 3";
}

TEST_F(YosysMapMuxVTest, ContinuousAssignment) {
  // line 4: assign y = s?a:b;
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);
  ASSERT_EQ(top->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const assign = top->getContAssigns()->at(0);
  const hldb::Operation *const operation = assign->getRhs<hldb::Operation>();
  ASSERT_NE(operation, nullptr);
  EXPECT_EQ(operation->getOpType(), vpiConditionOp);
  ASSERT_NE(operation->getOperands(), nullptr);
  ASSERT_EQ(operation->getOperands()->size(), 3u);
  {
    const hldb::RefObj *const operand = any_cast<hldb::RefObj>(operation->getOperands()->at(0));
    ASSERT_NE(operand, nullptr) << "operand 0";
    EXPECT_EQ(operand->getName(), std::string_view("s"));
  }
  {
    const hldb::RefObj *const operand = any_cast<hldb::RefObj>(operation->getOperands()->at(1));
    ASSERT_NE(operand, nullptr) << "operand 1";
    EXPECT_EQ(operand->getName(), std::string_view("a"));
  }
  {
    const hldb::RefObj *const operand = any_cast<hldb::RefObj>(operation->getOperands()->at(2));
    ASSERT_NE(operand, nullptr) << "operand 2";
    EXPECT_EQ(operand->getName(), std::string_view("b"));
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
