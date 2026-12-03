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

// IEEE 1800-2023 Sec 25.9: a virtual interface may be assigned from, and compared with ==, another
// virtual interface of the same type. v1 and v2 (line 28) are used in 'v1 = v2;' (line 31) and
// 'same = (v1 == v2);' (line 32).
// Source: tests/Google/chapter-25/ch25_suite2/25.9--if_virtual_eq_virtual.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class IfVirtualEqVirtualTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.9--if_virtual_eq_virtual.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // Statement 'index' of the begin-end block of the only initial procedure of top.
  static const hldb::Any *getInitialStmt(size_t index) {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr) || top->getProcesses()->empty()) return nullptr;
    const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
    const hldb::Begin *const blk = (init == nullptr) ? nullptr : init->getStmt<hldb::Begin>();
    if ((blk == nullptr) || (blk->getStmts() == nullptr) || (blk->getStmts()->size() <= index)) return nullptr;
    return blk->getStmts()->at(index);
  }

  static const hldb::Any *getActual(const hldb::Any *expr) {
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
    return (ref == nullptr) ? nullptr : ref->getActual();
  }
};

// Lines 31-32: 'v1 = v2;' and 'same = (v1 == v2);'
TEST_F(IfVirtualEqVirtualTest, AssignAndCompareVirtuals) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const v1 = hldb::findByName<hldb::Variable>("v1", top->getVariables());
  const hldb::Variable *const v2 = hldb::findByName<hldb::Variable>("v2", top->getVariables());
  ASSERT_NE(v1, nullptr) << "variable v1";
  ASSERT_NE(v2, nullptr) << "variable v2";

  const hldb::Assignment *const asgn = any_cast<hldb::Assignment>(getInitialStmt(0));
  ASSERT_NE(asgn, nullptr) << "v1 = v2;";
  EXPECT_EQ(getActual(asgn->getLhs()), v1);
  EXPECT_EQ(getActual(asgn->getRhs()), v2);

  const hldb::Assignment *const cmp = any_cast<hldb::Assignment>(getInitialStmt(1));
  ASSERT_NE(cmp, nullptr) << "same = (v1 == v2);";
  const hldb::Operation *const eq = cmp->getRhs<hldb::Operation>();
  ASSERT_NE(eq, nullptr) << "v1 == v2";
  EXPECT_EQ(eq->getOpType(), vpiEqOp);
  ASSERT_NE(eq->getOperands(), nullptr);
  ASSERT_EQ(eq->getOperands()->size(), 2u);
  EXPECT_EQ(getActual(eq->getOperands()->at(0)), v1);
  EXPECT_EQ(getActual(eq->getOperands()->at(1)), v2);
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfVirtualEqVirtualTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
