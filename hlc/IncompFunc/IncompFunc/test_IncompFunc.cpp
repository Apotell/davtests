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

// Tests for tests/IncompFunc/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (packages and module definitions as written, RefInstance for instances).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - top: 'output int o' is a variable (23.2.2.3)
//   - typedef enum logic [2:0] sp2v_e with A = 3'b000 and B = 3'b111, in this order (6.19)
//   - Function get_BA is automatic and returns 'sp2v_e [1:0]', a packed array of the enum (7.4.1 allows
//     packed arrays of enumerated types): packed, range [1:0], element type sp2v_e
//   - Its local variable out has the same type
//   - Body: 'out[0] = B;' (blocking; out[0] selects from out, B is the enum name B) then 'return out;'
//   - 'assign o = int'(get_BA())': a cast (6.24.1) to int whose operand is a call of get_BA
//   - No errors: the whole file is legal
// Not checked:
//   - The value of the cast (needs simulation)
//
// Source under test (line numbers match the .sv file):
//    1  module top(output int o);
//    2     typedef enum logic [2:0] {
//    3        A = 3'b000,
//    4        B = 3'b111
//    5     } sp2v_e;
//    6
//    7     function automatic sp2v_e [1:0] get_BA();
//    8        sp2v_e [1:0] out;
//    9        out[0] = B;
//   10        return out;
//   11     endfunction
//   12
//   13     assign o = int'(get_BA());
//   14  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/enum.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/int_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/parameter.h>
#include <hldb/ports.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/return_stmt.h>
#include <hldb/select.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/task_func.h>
#include <hldb/tf_call.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/typespec_member.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class IncompFuncTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "IncompFunc.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::Package *getPackage(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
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

  static const hldb::Typedef *getTypedef(const hldb::Scope *scope, std::string_view name) {
    return (scope == nullptr) ? nullptr : hldb::findByName<hldb::Typedef>(name, scope->getTypedefs());
  }

  // The type a reference to a type is bound to.
  static const hldb::Typespec *getTypeOf(const hldb::RefTypespec *ref) {
    return (ref == nullptr) ? nullptr : ref->getActual();
  }

  // The type a typedef gives a name to.
  static const hldb::Typespec *getAliased(const hldb::Typedef *td) {
    return (td == nullptr) ? nullptr : getTypeOf(td->getAlias());
  }

  static const hldb::Enum *getEnum(const hldb::Typedef *td) {
    const hldb::EnumTypespec *const et = any_cast<hldb::EnumTypespec>(getAliased(td));
    return (et == nullptr) ? nullptr : et->getEnum();
  }

  static const hldb::Struct *getStruct(const hldb::Typedef *td) {
    const hldb::StructTypespec *const st = any_cast<hldb::StructTypespec>(getAliased(td));
    return (st == nullptr) ? nullptr : st->getStruct();
  }

  static const hldb::EnumConst *getEnumConst(const hldb::Enum *en, std::string_view name) {
    return (en == nullptr) ? nullptr : hldb::findByName<hldb::EnumConst>(name, en->getEnumConsts());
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

  // Operand 'index' of an operation (operand order is fixed by the operator).
  static const hldb::Any *getOperand(const hldb::Any *expr, size_t index) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
    if ((op == nullptr) || (op->getOperands() == nullptr) || (index >= op->getOperands()->size())) return nullptr;
    return op->getOperands()->at(index);
  }

  // Argument 'index' of a task, function or system function call (argument order is significant).
  static const hldb::Any *getCallArg(const hldb::Any *call, size_t index) {
    const hldb::TFCall *const tf = any_cast<hldb::TFCall>(call);
    if ((tf == nullptr) || (tf->getArguments() == nullptr) || (index >= tf->getArguments()->size())) return nullptr;
    return tf->getArguments()->at(index)->getHighConn();
  }

  // An operation with the given operator.
  static const hldb::Operation *getOperation(const hldb::Any *expr, int opType) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
    return ((op != nullptr) && (op->getOpType() == opType)) ? op : nullptr;
  }

  static void expectConstant(const hldb::Any *expr, std::string_view text, std::string_view what) {
    const hldb::Constant *const c = any_cast<hldb::Constant>(expr);
    ASSERT_NE(c, nullptr) << what << ": expected the literal " << text;
    EXPECT_EQ(c->getDecompile(), text) << what;
  }

  // A logic typespec with one packed range [left:right] written as literals; no range when left is empty.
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
    expectConstant(lt->getRanges()->at(0)->getLeftExpr(), left, what);
    expectConstant(lt->getRanges()->at(0)->getRightExpr(), right, what);
  }

  // The int typespec of 'int' (signed) or 'int unsigned'.
  static void expectInt(const hldb::Typespec *ts, bool isSigned, std::string_view what) {
    const hldb::IntTypespec *const it = any_cast<hldb::IntTypespec>(ts);
    ASSERT_NE(it, nullptr) << what << " should be int";
    EXPECT_EQ(it->getSigned(), isSigned) << what;
  }

  // The statements of a begin-end block or a generate region; for a generate block, its nested generate
  // constructs (vpiGenStmt; IEEE 1800-2023 Sec 37.85 lists its other items by kind).
  static const hldb::AnyCollection *getBlockItems(const hldb::Any *block) {
    if (const hldb::Begin *const b = any_cast<hldb::Begin>(block)) return b->getStmts();
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(block)) return g->getGenStmts();
    if (const hldb::GenRegion *const r = any_cast<hldb::GenRegion>(block)) return r->getStmts();
    return nullptr;
  }

  // Every generate statement of type T among 'items', looking through generate regions.
  template <typename T>
  static std::vector<const T *> findGenerates(const hldb::AnyCollection *items) {
    std::vector<const T *> out;
    if (items == nullptr) return out;
    for (const hldb::Any *const item : *items) {
      if (const T *const t = any_cast<T>(item)) {
        out.emplace_back(t);
      } else if (item->getAnyType() == hldb::AnyType::GenRegion) {
        for (const T *const t : findGenerates<T>(getBlockItems(item))) out.emplace_back(t);
      }
    }
    return out;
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
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(item)) {
      if (g->getRefInstances() != nullptr) {
        for (const hldb::RefInstance *const ri : *g->getRefInstances()) out->emplace_back(ri);
      }
    }
    if (const hldb::AnyCollection *const items = getBlockItems(item)) {
      for (const hldb::Any *const i : *items) collectInstances(i, out);
    }
  }

  // Name of the module an instance refers to.
  static std::string_view getInstDefName(const hldb::RefInstance *inst) {
    if ((inst == nullptr) || (inst->getTypespec() == nullptr)) return {};
    return hldb::getDefName(inst->getTypespec()->getActual());
  }

  // The import declaration of 'pkg' in a scope (26.3): item is the imported name, or "*" for a wildcard.
  static const hldb::PackageImport *getImport(const hldb::Scope *scope, std::string_view pkg) {
    return (scope == nullptr) ? nullptr : hldb::findByName<hldb::PackageImport>(pkg, scope->getPackageImports());
  }

  static const hldb::Function *getFunction(const hldb::Module *mod, std::string_view name) {
    return (mod == nullptr) ? nullptr
                            : any_cast<hldb::Function>(hldb::findByName<hldb::TaskFunc>(name, mod->getTaskFuncs()));
  }

  // sp2v_e [1:0]: a packed array [1:0] of the enum sp2v_e.
  static void expectPackedEnumArray(const hldb::Typespec *ts, std::string_view what) {
    const hldb::ArrayTypespec *const at = any_cast<hldb::ArrayTypespec>(ts);
    ASSERT_NE(at, nullptr) << what << ": packed array";
    EXPECT_TRUE(at->getPacked()) << what;
    ASSERT_NE(at->getRange(), nullptr) << what;
    expectConstant(at->getRange()->getLeftExpr(), "1", what);
    expectConstant(at->getRange()->getRightExpr(), "0", what);
    const hldb::Typespec *const elem = getTypeOf(at->getElemTypespec());
    ASSERT_NE(elem, nullptr) << what;
    EXPECT_EQ(elem->getName(), std::string_view("sp2v_e")) << what << ": element type";
    const hldb::TypedefTypespec *const ref = any_cast<hldb::TypedefTypespec>(elem);
    ASSERT_NE(ref, nullptr) << what << ": element type is the typedef sp2v_e";
    EXPECT_EQ(ref->getTypedef(), getTypedef(getModule("top"), "sp2v_e")) << what;
  }

  // The statements of a subroutine body, in order.
  static std::vector<const hldb::Any *> getBodyStmts(const hldb::TaskFunc *tf) {
    std::vector<const hldb::Any *> out;
    if ((tf == nullptr) || (tf->getStmt() == nullptr)) return out;
    if (const hldb::Begin *const b = any_cast<hldb::Begin>(tf->getStmt())) {
      if (b->getStmts() != nullptr) {
        for (const hldb::Any *const s : *b->getStmts()) out.emplace_back(s);
      }
      return out;
    }
    out.emplace_back(tf->getStmt());
    return out;
  }
};

TEST_F(IncompFuncTest, EnumTypedef) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Enum *const en = getEnum(getTypedef(top, "sp2v_e"));
  ASSERT_NE(en, nullptr) << "sp2v_e is an enum typedef";
  expectLogic(getTypeOf(en->getBaseTypespec()), "2", "0", "base type");
  ASSERT_NE(en->getEnumConsts(), nullptr);
  ASSERT_EQ(en->getEnumConsts()->size(), 2u);
  const std::pair<const char *, const char *> consts[] = {{"A", "3'b000"}, {"B", "3'b111"}};
  for (size_t i = 0; i < 2; ++i) {
    EXPECT_EQ(en->getEnumConsts()->at(i)->getName(), std::string_view(consts[i].first));
    expectConstant(en->getEnumConsts()->at(i)->getValue(), consts[i].second, consts[i].first);
  }
}

TEST_F(IncompFuncTest, OutputPort) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getPorts(), nullptr);
  ASSERT_EQ(top->getPorts()->size(), 1u);
  EXPECT_EQ(top->getPorts()->at(0)->getDirection(), vpiOutput);
  ASSERT_NE(getVar(top, "o"), nullptr) << "output int o is a variable";
}

// function automatic sp2v_e [1:0] get_BA(); sp2v_e [1:0] out; ...
TEST_F(IncompFuncTest, FunctionSignature) {
  const hldb::Function *const f = getFunction(getModule("top"), "get_BA");
  ASSERT_NE(f, nullptr) << "function get_BA";
  EXPECT_TRUE(f->getAutomatic());
  EXPECT_TRUE((f->getIODecls() == nullptr) || f->getIODecls()->empty()) << "no arguments";
  expectPackedEnumArray(getTypeOf(f->getReturn()), "return type");
  const hldb::Variable *const out = getVar(f, "out");
  ASSERT_NE(out, nullptr) << "local variable out";
  expectPackedEnumArray(getTypeOf(out->getTypespec()), "out");
}

// out[0] = B; return out;
TEST_F(IncompFuncTest, FunctionBody) {
  const hldb::Module *const top = getModule("top");
  const hldb::Function *const f = getFunction(top, "get_BA");
  ASSERT_NE(f, nullptr);
  const hldb::Variable *const out = getVar(f, "out");
  const std::vector<const hldb::Any *> stmts = getBodyStmts(f);
  ASSERT_EQ(stmts.size(), 2u) << "two statements";
  const hldb::Assignment *const as = any_cast<hldb::Assignment>(stmts[0]);
  ASSERT_NE(as, nullptr) << "out[0] = B";
  EXPECT_TRUE(as->getBlocking());
  EXPECT_NE(any_cast<hldb::Select>(as->getLhs()), nullptr) << "out[0] is a select";
  EXPECT_EQ(getRootActual(as->getLhs()), out);
  EXPECT_EQ(getRootActual(as->getRhs()), getEnumConst(getEnum(getTypedef(top, "sp2v_e")), "B"));
  const hldb::ReturnStmt *const ret = any_cast<hldb::ReturnStmt>(stmts[1]);
  ASSERT_NE(ret, nullptr) << "return out";
  EXPECT_EQ(getRootActual(ret->getCondition()), out);
}

// assign o = int'(get_BA());
TEST_F(IncompFuncTest, CastOfCall) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);
  ASSERT_EQ(top->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const ca = top->getContAssigns()->at(0);
  EXPECT_EQ(getRootActual(ca->getLhs()), getVar(top, "o"));
  const hldb::Operation *const cast = getOperation(ca->getRhs(), vpiCastOp);
  ASSERT_NE(cast, nullptr) << "int'(...)";
  expectInt(hldb::getTypespec(cast), true, "cast target type");
  ASSERT_NE(cast->getOperands(), nullptr);
  const hldb::FuncCall *call = nullptr;
  for (const hldb::Any *const operand : *cast->getOperands()) {
    if (const hldb::FuncCall *const fc = any_cast<hldb::FuncCall>(operand)) call = fc;
  }
  ASSERT_NE(call, nullptr) << "get_BA() is cast";
  EXPECT_EQ(call->getName(), std::string_view("get_BA"));
  EXPECT_EQ(call->getTaskFunc(), getFunction(top, "get_BA")) << "the call is bound to the function";
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IncompFuncTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
