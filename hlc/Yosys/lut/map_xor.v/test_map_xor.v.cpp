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

// Tests for tests/Yosys/lut/map_xor.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: port declarations in a module whose list of ports is empty.
// Checked:
//   - 'module top();' declares an empty list of ports, so the port declarations of a, b, y name no port of the
//     list, which is an error (23.2.2.1): CompPortDeclarationNotInPortList, at each name
//   - The continuous assignment of line 4 and its operation (vpiBitXorOp)
//   - The declarations being rejected, the operands read at line 4 are declared nowhere; an implicit net is
//     declared only for the target of a continuous assignment, not for a name it reads (6.10):
//     CompUndefinedVariable, at each operand
//
// Source under test (line numbers match the .v file):
//    1  module top();
//    2      input a, b;
//    3      output y;
//    4      assign y = a^b;
//    5  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysMapXorVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "map_xor.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

// 23.2.2.1: lines 2-3, a port declaration shall name a port of the list of ports, and the list is empty.
TEST_F(YosysMapXorVTest, ReportsCompPortDeclarationNotInPortList) {
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("a"), 2, 11), nullptr)
      << "23.2.2.1: a (line 2) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("b"), 2, 14), nullptr)
      << "23.2.2.1: b (line 2) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("y"), 3, 12), nullptr)
      << "23.2.2.1: y (line 3) is not in the list of ports of top";
}

// 6.10: line 4, 'assign y = a^b;' -- the operands are declared nowhere, since their port declarations are rejected,
// and only the target of a continuous assignment is declared implicitly.
TEST_F(YosysMapXorVTest, ReportsCompUndefinedVariable) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("a"), 4, 16), nullptr)
      << "6.10: a, read at line 4, is not declared";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 4, 18), nullptr)
      << "6.10: b, read at line 4, is not declared";
}

// 10.3.2, 11.4: line 4, 'assign y = a^b;'
TEST_F(YosysMapXorVTest, ContinuousAssignment) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  ASSERT_NE(top->getContAssigns(), nullptr);
  ASSERT_EQ(top->getContAssigns()->size(), 1u) << "10.3.2: one continuous assignment";
  const hldb::ContAssign *const assign = top->getContAssigns()->at(0);
  const hldb::Operation *const operation = assign->getRhs<hldb::Operation>();
  ASSERT_NE(operation, nullptr) << "the rhs is an operation";
  EXPECT_EQ(operation->getOpType(), vpiBitXorOp) << "11.4: the operator of the rhs";
  ASSERT_NE(operation->getOperands(), nullptr);
  ASSERT_EQ(operation->getOperands()->size(), 2u) << "11.4: the operands of the rhs";
  {
    const hldb::RefObj *const operand = any_cast<hldb::RefObj>(operation->getOperands()->at(0));
    ASSERT_NE(operand, nullptr) << "operand 0 is a reference";
    EXPECT_EQ(operand->getName(), std::string_view("a")) << "operand 0";
  }
  {
    const hldb::RefObj *const operand = any_cast<hldb::RefObj>(operation->getOperands()->at(1));
    ASSERT_NE(operand, nullptr) << "operand 1 is a reference";
    EXPECT_EQ(operand->getName(), std::string_view("b")) << "operand 1";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
