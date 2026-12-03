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

// IEEE 1800-2023 Sec 25.8: interface parameters are used like module parameters; here AWIDTH
// (line 23) sizes the argument of the modport import prototype (line 24) and of the task (line 25).
// Source: tests/Google/chapter-25/ch25_suite2/25.8--if_param_modport_prototype.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/modport.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/task.h>
#include <hldb/task_decl.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class IfParamModportPrototypeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.8--if_param_modport_prototype.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getBus() {
    return hldb::findByDefName<hldb::Interface>("simple_bus", m_design->getAllInterfaces());
  }

  // Left bound of the first packed range of a declaration, kept on the IODecl or on its type.
  static const hldb::Expr *getLeftBound(const hldb::IODecl *io) {
    if (io == nullptr) return nullptr;
    if ((io->getRanges() != nullptr) && !io->getRanges()->empty()) return io->getRanges()->at(0)->getLeftExpr();
    const hldb::RefTypespec *const rt = io->getTypespec();
    const hldb::LogicTypespec *const lt = (rt == nullptr) ? nullptr : any_cast<hldb::LogicTypespec>(rt->getActual());
    if ((lt == nullptr) || (lt->getRanges() == nullptr) || lt->getRanges()->empty()) return nullptr;
    return lt->getRanges()->at(0)->getLeftExpr();
  }

  // 'AWIDTH-1': a subtraction whose first operand refers to the parameter AWIDTH.
  static void expectParamMinusOne(const hldb::Expr *expr, const hldb::Parameter *param) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
    ASSERT_NE(op, nullptr) << "left bound AWIDTH-1";
    EXPECT_EQ(op->getOpType(), vpiSubOp);
    ASSERT_NE(op->getOperands(), nullptr);
    ASSERT_EQ(op->getOperands()->size(), 2u);
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(op->getOperands()->at(0));
    ASSERT_NE(ref, nullptr) << "AWIDTH";
    EXPECT_EQ(ref->getActual(), param);
  }
};

// Line 24: 'import task Read(input logic [AWIDTH-1:0] raddr)' -- raddr is sized by AWIDTH.
TEST_F(IfParamModportPrototypeTest, PrototypeArgSizedByParam) {
  const hldb::Interface *const bus = getBus();
  ASSERT_NE(bus, nullptr);
  const hldb::Parameter *const awidth = hldb::findByName<hldb::Parameter>("AWIDTH", bus->getParameters());
  ASSERT_NE(awidth, nullptr) << "parameter AWIDTH";
  const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("initiator", bus->getModports());
  ASSERT_NE(mp, nullptr) << "modport initiator";
  const hldb::IODecl *const imp = hldb::findByName<hldb::IODecl>("Read", mp->getIODecls());
  ASSERT_NE(imp, nullptr) << "initiator should list Read";
  const hldb::TaskDecl *const proto = imp->getExpr<hldb::TaskDecl>();
  ASSERT_NE(proto, nullptr) << "full task prototype of Read";
  expectParamMinusOne(getLeftBound(hldb::findByName<hldb::IODecl>("raddr", proto->getIODecls())), awidth);
}

// Line 25: 'task Read(input logic [AWIDTH-1:0] raddr);' -- the definition is sized by AWIDTH too.
TEST_F(IfParamModportPrototypeTest, DefinitionArgSizedByParam) {
  const hldb::Interface *const bus = getBus();
  ASSERT_NE(bus, nullptr);
  const hldb::Parameter *const awidth = hldb::findByName<hldb::Parameter>("AWIDTH", bus->getParameters());
  ASSERT_NE(awidth, nullptr) << "parameter AWIDTH";
  const hldb::Task *const task = hldb::findByName<hldb::Task>("Read", bus->getTaskFuncs());
  ASSERT_NE(task, nullptr) << "task Read";
  expectParamMinusOne(getLeftBound(hldb::findByName<hldb::IODecl>("raddr", task->getIODecls())), awidth);
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfParamModportPrototypeTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
