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

// Tests for tests/ImplicitFuncArgAndReturn/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (module definitions, RefInstance for instances, generate constructs as written).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - sub: parameter int M_SECURE = 1; ScratchPad: parameter M00_SECURE = 1'b0 (implicit type)
//   - function w_1(input val): implicit 1-bit logic return, input val of type logic (13.3);
//     the body assigns the function name: w_1 = val
//   - m1 is an instance of sub with the override .M_SECURE({ w_1(M00_SECURE) }): by name, the value
//     is a concatenation of one call to w_1, bound to the function, whose argument is M00_SECURE
//     (13.4.3: a constant function call may appear in a parameter value)
//   - No errors: the whole file is legal
// Not checked:
//   - The value of the override after evaluation (1'b0, needs elaboration)
//
// Source under test (line numbers match the .sv file):
//   1
//   2
//   3  module sub();
//   4     parameter int M_SECURE = 1;
//   5
//   6  endmodule // sub
//   7
//   8
//   9  module ScratchPad (
//  10
//  11  );
//  12     parameter M00_SECURE = 1'b0;
//  13
//  14
//  15  function w_1(input val);
//  16      w_1 = val;
//  17  endfunction
//  18
//  19    // parameter D = w_1(M00_SECURE);
//  20     //sub #( .M_SECURE( w_1(M00_SECURE) )) m1();
//  21     sub #( .M_SECURE({ w_1(M00_SECURE) })) m1();
//  22
//  23
//  24  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/task_func.h>
#include <hldb/tf_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class ImplicitFuncArgAndReturnTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ImplicitFuncArgAndReturn.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::Net *getNet(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Net>(name, hldb::getNets(scope));
  }

  static const hldb::Variable *getVar(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Variable>(name, hldb::getVariables(scope));
  }

  static const hldb::Parameter *getParam(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Parameter>(name, hldb::getParameters(scope));
  }

  static const hldb::RefInstance *getInst(const hldb::Module *mod, std::string_view name) {
    return (mod == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, mod->getRefInstances());
  }

  // Name of the module an instance refers to.
  static std::string_view getInstDefName(const hldb::RefInstance *inst) {
    if ((inst == nullptr) || (inst->getTypespec() == nullptr)) return {};
    return hldb::getDefName(inst->getTypespec()->getActual());
  }

  // Strips selects and returns what the innermost reference is bound to.
  static const hldb::Any *getRootActual(const hldb::Any *expr) {
    while (expr != nullptr) {
      if (const hldb::Select *const sel = any_cast<hldb::Select>(expr)) {
        expr = sel->getPrefix();
        continue;
      }
      if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return ref->getActual();
      return expr;
    }
    return nullptr;
  }

  // The statements of a begin-end block or a generate region; for a generate block, its nested generate
  // constructs (vpiGenStmt; IEEE 1800-2023 Sec 37.85 lists its other items by kind).
  static const hldb::AnyCollection *getBlockItems(const hldb::Any *block) {
    if (const hldb::Begin *const b = any_cast<hldb::Begin>(block)) return b->getStmts();
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(block)) return g->getGenStmts();
    if (const hldb::GenRegion *const r = any_cast<hldb::GenRegion>(block)) return r->getStmts();
    return nullptr;
  }

  // First generate statement of type T among 'items', looking through generate regions.
  template <typename T>
  static const T *findGenerate(const hldb::AnyCollection *items) {
    if (items == nullptr) return nullptr;
    for (const hldb::Any *const item : *items) {
      if (const T *const t = any_cast<T>(item)) return t;
      if (item->getAnyType() == hldb::AnyType::GenRegion) {
        if (const T *const t = findGenerate<T>(getBlockItems(item))) return t;
      }
    }
    return nullptr;
  }

  // Every instance found in 'item', including nested blocks and generate constructs.
  static void collectInstances(const hldb::Any *item, std::vector<const hldb::RefInstance *> *out) {
    if (item == nullptr) return;
    if (const hldb::RefInstance *const ri = any_cast<hldb::RefInstance>(item)) {
      out->emplace_back(ri);
      return;
    }
    if (const hldb::GenIfElse *const g = any_cast<hldb::GenIfElse>(item)) {
      collectInstances(g->getStmt(), out);
      collectInstances(g->getElseStmt(), out);
      return;
    }
    if (const hldb::GenIf *const g = any_cast<hldb::GenIf>(item)) {
      collectInstances(g->getStmt(), out);
      return;
    }
    if (const hldb::GenFor *const g = any_cast<hldb::GenFor>(item)) {
      collectInstances(g->getStmt(), out);
      return;
    }
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(item)) {
      if (g->getRefInstances() != nullptr) {
        for (const hldb::RefInstance *const ri : *g->getRefInstances()) out->emplace_back(ri);
      }
    }
    if (const hldb::AnyCollection *const items = getBlockItems(item)) {
      for (const hldb::Any *const i : *items) collectInstances(i, out);
    }
  }

  // The expression connected at position 'index' of a positional instance (vpiHighConn).
  static const hldb::Any *getArg(const hldb::RefInstance *inst, size_t index) {
    if ((inst == nullptr) || (inst->getArguments() == nullptr) || (index >= inst->getArguments()->size())) {
      return nullptr;
    }
    return inst->getArguments()->at(index)->getHighConn();
  }

  // Left/right bounds of a range, as written.
  static void expectRange(const hldb::Range *r, std::string_view left, std::string_view right, std::string_view what) {
    ASSERT_NE(r, nullptr) << what;
    const hldb::Constant *const l = any_cast<hldb::Constant>(r->getLeftExpr());
    const hldb::Constant *const rt = any_cast<hldb::Constant>(r->getRightExpr());
    ASSERT_NE(l, nullptr) << what << ": left bound";
    ASSERT_NE(rt, nullptr) << what << ": right bound";
    EXPECT_EQ(l->getDecompile(), left) << what;
    EXPECT_EQ(rt->getDecompile(), right) << what;
  }

  // True when an event of one of 'codes' is reported on a line in [first, last].
  bool anyEvent(std::initializer_list<uint32_t> codes, uint32_t first, uint32_t last) {
    for (const uint32_t code : codes) {
      for (uint32_t line = first; line <= last; ++line) {
        if (!findEvents(code, line).empty()) return true;
      }
    }
    return false;
  }
};

static const hldb::Function *getFunction(const hldb::Module *mod, std::string_view name) {
  if (mod == nullptr) return nullptr;
  return any_cast<hldb::Function>(hldb::findByName<hldb::TaskFunc>(name, mod->getTaskFuncs()));
}

// A logic typespec with the given packed range, or with no range when left is empty.
static void expectLogic(const hldb::Typespec *ts, std::string_view left, std::string_view right,
                        std::string_view what) {
  const hldb::LogicTypespec *const lt = any_cast<hldb::LogicTypespec>(ts);
  ASSERT_NE(lt, nullptr) << what << " should be logic";
  if (left.empty()) {
    EXPECT_TRUE((lt->getRanges() == nullptr) || lt->getRanges()->empty()) << what << " is 1 bit";
    return;
  }
  ASSERT_NE(lt->getRanges(), nullptr) << what;
  ASSERT_EQ(lt->getRanges()->size(), 1u) << what;
  const hldb::Constant *const l = any_cast<hldb::Constant>(lt->getRanges()->at(0)->getLeftExpr());
  const hldb::Constant *const r = any_cast<hldb::Constant>(lt->getRanges()->at(0)->getRightExpr());
  ASSERT_NE(l, nullptr) << what;
  ASSERT_NE(r, nullptr) << what;
  EXPECT_EQ(l->getDecompile(), left) << what;
  EXPECT_EQ(r->getDecompile(), right) << what;
}

static const hldb::Typespec *getReturnType(const hldb::Function *f) {
  return ((f == nullptr) || (f->getReturn() == nullptr)) ? nullptr : f->getReturn()->getActual();
}

static const hldb::Typespec *getArgType(const hldb::IODecl *io) {
  return ((io == nullptr) || (io->getTypespec() == nullptr)) ? nullptr : io->getTypespec()->getActual();
}

TEST_F(ImplicitFuncArgAndReturnTest, Parameters) {
  const hldb::Parameter *const ms = getParam(getModule("sub"), "M_SECURE");
  const hldb::Parameter *const m0 = getParam(getModule("ScratchPad"), "M00_SECURE");
  ASSERT_NE(ms, nullptr);
  ASSERT_NE(m0, nullptr);
  EXPECT_FALSE(ms->getLocalParam());
  EXPECT_FALSE(m0->getLocalParam());
  const hldb::Constant *const v = any_cast<hldb::Constant>(m0->getExpr());
  ASSERT_NE(v, nullptr);
  EXPECT_EQ(v->getDecompile(), std::string_view("1'b0"));
}

TEST_F(ImplicitFuncArgAndReturnTest, Function) {
  const hldb::Function *const f = getFunction(getModule("ScratchPad"), "w_1");
  ASSERT_NE(f, nullptr) << "function w_1";
  expectLogic(getReturnType(f), "", "", "return type");
  ASSERT_NE(f->getIODecls(), nullptr);
  ASSERT_EQ(f->getIODecls()->size(), 1u);
  EXPECT_EQ(f->getIODecls()->at(0)->getName(), std::string_view("val"));
  EXPECT_EQ(f->getIODecls()->at(0)->getDirection(), vpiInput);
  expectLogic(getArgType(f->getIODecls()->at(0)), "", "", "val");
  const hldb::Assignment *const a = any_cast<hldb::Assignment>(f->getStmt());
  ASSERT_NE(a, nullptr) << "w_1 = val";
  const hldb::Any *const lhs = getRootActual(a->getLhs());
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("w_1")) << "assignment to the function name";
}

// sub #( .M_SECURE({ w_1(M00_SECURE) })) m1();
TEST_F(ImplicitFuncArgAndReturnTest, OverrideWithFunctionCall) {
  const hldb::Module *const sp = getModule("ScratchPad");
  const hldb::RefInstance *const m1 = getInst(sp, "m1");
  ASSERT_NE(m1, nullptr);
  EXPECT_EQ(getInstDefName(m1), std::string_view("sub"));
  ASSERT_NE(m1->getTypespec(), nullptr);
  const hldb::ModuleTypespec *const mts = any_cast<hldb::ModuleTypespec>(m1->getTypespec()->getActual());
  ASSERT_NE(mts, nullptr);
  ASSERT_NE(mts->getParamAssigns(), nullptr);
  ASSERT_EQ(mts->getParamAssigns()->size(), 1u);
  const hldb::ParamAssign *const pa = mts->getParamAssigns()->at(0);
  ASSERT_NE(pa->getLhs(), nullptr);
  EXPECT_EQ(pa->getLhs()->getName(), std::string_view("M_SECURE"));
  EXPECT_TRUE(pa->getConnByName());
  const hldb::Operation *const cat = any_cast<hldb::Operation>(pa->getRhs());
  ASSERT_NE(cat, nullptr) << "{ w_1(M00_SECURE) }";
  EXPECT_EQ(cat->getOpType(), vpiConcatOp);
  ASSERT_NE(cat->getOperands(), nullptr);
  ASSERT_EQ(cat->getOperands()->size(), 1u);
  const hldb::TFCall *const call = any_cast<hldb::TFCall>(cat->getOperands()->at(0));
  ASSERT_NE(call, nullptr) << "w_1(M00_SECURE)";
  EXPECT_EQ(call->getName(), std::string_view("w_1"));
  EXPECT_EQ(call->getTaskFunc(), getFunction(sp, "w_1")) << "bound to ScratchPad's w_1";
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  EXPECT_EQ(getRootActual(call->getArguments()->at(0)->getHighConn()), getParam(sp, "M00_SECURE"));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(ImplicitFuncArgAndReturnTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
