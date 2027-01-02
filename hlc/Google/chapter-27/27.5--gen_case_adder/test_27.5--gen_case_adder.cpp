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

// IEEE 1800-2023 Sec 27.5, Example 3: a case-generate on parameter WIDTH picks one of three
// blocks, all named adder: item 1 instantiates adder_1bit x1, item 2 adder_2bit x1, and the
// default item adder_cla #(WIDTH) x1. Sec 27.5: "it is permissible for there to be more than one
// block with the same name within a single conditional generate construct".
//
// Sec 27.5, Example 4, the memory module dimm: a case-generate on the
// concatenation {MEM_SIZE, MEM_WIDTH} with the item {32'd8, 32'd16} selects block memory, which
// holds a loop generate construct (block array word16, one sms_08b216t0 instance p per element)
// and a task read_mem. The task calls read_mem of each instance through the block array:
// word16[3].p.read_mem (Sec 23.6 instance select, Sec 27.4 "If the generate block is named, it is
// a declaration of an array of generate block instances"). The standard prints word[3].p.read_mem;
// the loop block is named word16, so the fixture uses word16. Only the first case item of the
// example is kept, and module sms_08b216t0 is given a task read_mem so the calls resolve.
// Source: tests/Google/chapter-27/27.5--gen_case_adder.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/case_item.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_case.h>
#include <hldb/gen_for.h>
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
#include <hldb/select.h>
#include <hldb/task.h>
#include <hldb/task_call.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class GenCaseAdderTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_case_adder.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The index-th generate construct written directly in module 'name' (in textual order).
  template <typename T>
  static const T *genStmt(std::string_view name, size_t index) {
    const hldb::Module *const m = getModule(name);
    if ((m == nullptr) || (m->getGenStmts() == nullptr) || (index >= m->getGenStmts()->size())) return nullptr;
    return any_cast<T>(m->getGenStmts()->at(index));
  }

  // What the reference at the root of a (possibly nested) select is bound to.
  static const hldb::Any *rootActual(const hldb::Any *expr) {
    while ((expr != nullptr) && (expr->getAnyType() != hldb::AnyType::RefObj)) {
      const hldb::Select *const sel = any_cast<hldb::Select>(expr);
      if (sel == nullptr) return nullptr;
      expr = sel->getPrefix();
    }
    return (expr == nullptr) ? nullptr : static_cast<const hldb::RefObj *>(expr)->getActual();
  }

  // Parameter 'name' in 'params' with constant default 'value' and the given local-ness.
  template <typename C>
  static void expectParam(const C *params, std::string_view name, std::string_view value, bool local) {
    const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>(name, params);
    ASSERT_NE(p, nullptr) << name;
    EXPECT_EQ(p->getLocalParam(), local) << name;
    const hldb::Constant *const c = p->getExpr<hldb::Constant>();
    ASSERT_NE(c, nullptr) << name;
    EXPECT_EQ(c->getDecompile(), value) << name;
  }

  // Ports of module 'name', in order, with their directions.
  static void expectPorts(std::string_view name, const std::vector<std::pair<std::string_view, int32_t>> &ports) {
    const hldb::Module *const m = getModule(name);
    ASSERT_NE(m, nullptr) << name;
    ASSERT_NE(m->getPorts(), nullptr) << name;
    ASSERT_EQ(m->getPorts()->size(), ports.size()) << name;
    for (size_t k = 0; k < ports.size(); ++k) {
      const hldb::Port *const p = m->getPorts()->at(k);
      EXPECT_EQ(p->getName(), ports[k].first) << name << " port " << k;
      EXPECT_EQ(p->getDirection(), ports[k].second) << name << " port " << ports[k].first;
    }
  }

  // What the expression connected to port 'index' of an instance is bound to.
  static const hldb::Any *argActual(const hldb::RefInstance *inst, size_t index) {
    if ((inst == nullptr) || (inst->getArguments() == nullptr) || (index >= inst->getArguments()->size())) {
      return nullptr;
    }
    const hldb::NamedArgument *const arg = inst->getArguments()->at(index);
    return rootActual(arg->getHighConn());
  }

  static const hldb::GenCase *getCase() {
    const hldb::GenRegion *const region = genStmt<hldb::GenRegion>("adder_top", 0);
    if ((region == nullptr) || (region->getStmts() == nullptr) || (region->getStmts()->size() != 1)) return nullptr;
    return any_cast<hldb::GenCase>(region->getStmts()->at(0));
  }

  static const hldb::CaseItem *getItem(size_t index) {
    const hldb::GenCase *const gc = getCase();
    if ((gc == nullptr) || (gc->getCaseItems() == nullptr) || (index >= gc->getCaseItems()->size())) return nullptr;
    return gc->getCaseItems()->at(index);
  }

  static void checkAdder(const hldb::GenBlock *block, std::string_view module) {
    ASSERT_NE(block, nullptr) << module;
    EXPECT_EQ(block->getName(), std::string_view("adder"));
    const hldb::RefInstance *const x1 = hldb::findByName<hldb::RefInstance>("x1", block->getRefInstances());
    ASSERT_NE(x1, nullptr) << module;
    ASSERT_NE(x1->getTypespec(), nullptr);
    const hldb::ModuleTypespec *const mt = x1->getTypespec()->getActual<hldb::ModuleTypespec>();
    ASSERT_NE(mt, nullptr);
    EXPECT_EQ(mt->getDefName(), module);
  }

  // The case-generate of module dimm (Example 4).
  static const hldb::GenCase *getDimmCase() {
    const hldb::Module *const m = getModule("dimm");
    if ((m == nullptr) || (m->getGenStmts() == nullptr) || (m->getGenStmts()->size() != 1)) return nullptr;
    return any_cast<hldb::GenCase>(m->getGenStmts()->at(0));
  }

  static const hldb::GenBlock *getMemory() {
    const hldb::GenCase *const gc = getDimmCase();
    if ((gc == nullptr) || (gc->getCaseItems() == nullptr) || (gc->getCaseItems()->size() != 1)) return nullptr;
    return gc->getCaseItems()->at(0)->getStmt<hldb::GenBlock>();
  }

  static const hldb::GenBlock *getWord16() {
    const hldb::GenBlock *const memory = getMemory();
    if ((memory == nullptr) || (memory->getGenStmts() == nullptr) || (memory->getGenStmts()->size() != 1)) {
      return nullptr;
    }
    const hldb::GenFor *const gf = any_cast<hldb::GenFor>(memory->getGenStmts()->at(0));
    return (gf == nullptr) ? nullptr : gf->getStmt<hldb::GenBlock>();
  }

  // 'expr' is a concatenation of two operands; returns them, or nullptr when it is not.
  static const hldb::Operation *getConcat(const hldb::Any *expr) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
    if ((op == nullptr) || (op->getOpType() != vpiConcatOp) || (op->getOperands() == nullptr) ||
        (op->getOperands()->size() != 2)) {
      return nullptr;
    }
    return op;
  }
};

TEST_F(GenCaseAdderTest, CaseOnWidth) {
  const hldb::GenCase *const gc = getCase();
  ASSERT_NE(gc, nullptr);
  const hldb::Module *const m = getModule("adder_top");
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(rootActual(gc->getCondition()), hldb::findByName<hldb::Parameter>("WIDTH", m->getParameters()));
  ASSERT_NE(gc->getCaseItems(), nullptr);
  EXPECT_EQ(gc->getCaseItems()->size(), 3u);
}

TEST_F(GenCaseAdderTest, ItemOneInstantiatesAdder1bit) {
  const hldb::CaseItem *const item = getItem(0);
  ASSERT_NE(item, nullptr);
  ASSERT_NE(item->getExprs(), nullptr);
  ASSERT_EQ(item->getExprs()->size(), 1u);
  const hldb::Constant *const one = any_cast<hldb::Constant>(item->getExprs()->at(0));
  ASSERT_NE(one, nullptr);
  EXPECT_EQ(one->getDecompile(), std::string_view("1"));
  checkAdder(item->getStmt<hldb::GenBlock>(), "adder_1bit");
}

TEST_F(GenCaseAdderTest, ItemTwoInstantiatesAdder2bit) {
  const hldb::CaseItem *const item = getItem(1);
  ASSERT_NE(item, nullptr);
  ASSERT_NE(item->getExprs(), nullptr);
  ASSERT_EQ(item->getExprs()->size(), 1u);
  const hldb::Constant *const two = any_cast<hldb::Constant>(item->getExprs()->at(0));
  ASSERT_NE(two, nullptr);
  EXPECT_EQ(two->getDecompile(), std::string_view("2"));
  checkAdder(item->getStmt<hldb::GenBlock>(), "adder_2bit");
}

TEST_F(GenCaseAdderTest, DefaultInstantiatesAdderClaWithWidth) {
  const hldb::CaseItem *const item = getItem(2);
  ASSERT_NE(item, nullptr);
  EXPECT_TRUE((item->getExprs() == nullptr) || item->getExprs()->empty()) << "default:";
  const hldb::GenBlock *const blk = item->getStmt<hldb::GenBlock>();
  checkAdder(blk, "adder_cla");
  ASSERT_NE(blk, nullptr);
  const hldb::RefInstance *const x1 = hldb::findByName<hldb::RefInstance>("x1", blk->getRefInstances());
  ASSERT_NE(x1, nullptr);
  ASSERT_NE(x1->getTypespec(), nullptr);
  const hldb::ModuleTypespec *const mt = x1->getTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(mt, nullptr);
  ASSERT_NE(mt->getParamAssigns(), nullptr);
  ASSERT_EQ(mt->getParamAssigns()->size(), 1u);
  const hldb::Module *const m = getModule("adder_top");
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(rootActual(mt->getParamAssigns()->at(0)->getRhs()),
            hldb::findByName<hldb::Parameter>("WIDTH", m->getParameters()));
}

TEST_F(GenCaseAdderTest, ModuleHeaders) {
  for (const char *const name : {"adder_1bit", "adder_2bit", "adder_cla", "adder_top"}) {
    expectPorts(name, {{"co", vpiOutput}, {"sum", vpiOutput}, {"a", vpiInput}, {"b", vpiInput}, {"ci", vpiInput}});
  }
  const hldb::Module *const cla = getModule("adder_cla");
  ASSERT_NE(cla, nullptr);
  expectParam(cla->getParameters(), "W", "4", false);
  const hldb::Module *const top = getModule("adder_top");
  ASSERT_NE(top, nullptr);
  expectParam(top->getParameters(), "WIDTH", "4", false);
}

TEST_F(GenCaseAdderTest, InstancesConnectToTopPorts) {
  const hldb::Module *const m = getModule("adder_top");
  ASSERT_NE(m, nullptr);

  const char *const nets[] = {"co", "sum", "a", "b", "ci"};
  for (size_t i = 0; i < 3; ++i) {
    const hldb::CaseItem *const item = getItem(i);
    ASSERT_NE(item, nullptr) << i;
    const hldb::GenBlock *const blk = item->getStmt<hldb::GenBlock>();
    ASSERT_NE(blk, nullptr) << i;
    const hldb::RefInstance *const x1 = hldb::findByName<hldb::RefInstance>("x1", blk->getRefInstances());
    ASSERT_NE(x1, nullptr) << i;
    ASSERT_NE(x1->getArguments(), nullptr) << i;
    ASSERT_EQ(x1->getArguments()->size(), 5u) << i;
    for (size_t k = 0; k < 5; ++k) {
      EXPECT_EQ(argActual(x1, k), hldb::findByName<hldb::Net>(nets[k], m->getNets())) << "item " << i << " port " << k;
    }
  }
}

TEST_F(GenCaseAdderTest, CaseOnConcatenationOfParameters) {
  const hldb::Module *const m = getModule("dimm");
  ASSERT_NE(m, nullptr);
  const hldb::GenCase *const gc = getDimmCase();
  ASSERT_NE(gc, nullptr) << "case ({MEM_SIZE, MEM_WIDTH})";
  EXPECT_EQ(gc->getStartLine(), 64u);
  const hldb::Operation *const op = getConcat(gc->getCondition());
  ASSERT_NE(op, nullptr) << "{MEM_SIZE, MEM_WIDTH}";
  EXPECT_EQ(hldb::getActual(op->getOperands()->at(0)),
            hldb::findByName<hldb::Parameter>("MEM_SIZE", m->getParameters()));
  EXPECT_EQ(hldb::getActual(op->getOperands()->at(1)),
            hldb::findByName<hldb::Parameter>("MEM_WIDTH", m->getParameters()));
}

TEST_F(GenCaseAdderTest, ItemIsAConcatenationOfConstants) {
  const hldb::GenCase *const gc = getDimmCase();
  ASSERT_NE(gc, nullptr);
  ASSERT_NE(gc->getCaseItems(), nullptr);
  ASSERT_EQ(gc->getCaseItems()->size(), 1u) << "{32'd8, 32'd16}: ...";
  const hldb::CaseItem *const item = gc->getCaseItems()->at(0);
  ASSERT_NE(item->getExprs(), nullptr);
  ASSERT_EQ(item->getExprs()->size(), 1u);
  const hldb::Operation *const op = getConcat(item->getExprs()->at(0));
  ASSERT_NE(op, nullptr) << "{32'd8, 32'd16}";
  const char *const values[] = {"32'd8", "32'd16"};
  for (size_t k = 0; k < 2; ++k) {
    const hldb::Constant *const c = any_cast<hldb::Constant>(op->getOperands()->at(k));
    ASSERT_NE(c, nullptr) << values[k];
    EXPECT_EQ(c->getDecompile(), std::string_view(values[k]));
    EXPECT_EQ(c->getSize(), 32) << values[k];
  }
}

TEST_F(GenCaseAdderTest, BlockMemoryHoldsLoopAndTask) {
  const hldb::GenBlock *const memory = getMemory();
  ASSERT_NE(memory, nullptr) << "begin: memory ... end";
  EXPECT_EQ(memory->getName(), std::string_view("memory"));
  EXPECT_EQ(memory->getStartLine(), 66u);
  EXPECT_EQ(memory->getEndLine(), 83u);
  ASSERT_NE(memory->getGenStmts(), nullptr);
  ASSERT_EQ(memory->getGenStmts()->size(), 1u) << "for (i=0; i<4; i=i+1) begin:word16";
  EXPECT_EQ(memory->getGenStmts()->at(0)->getAnyType(), hldb::AnyType::GenFor);
  const hldb::Task *const t = hldb::findByName<hldb::Task>("read_mem", memory->getTaskFuncs());
  ASSERT_NE(t, nullptr) << "task read_mem in block memory";
  EXPECT_EQ(t->getStartLine(), 73u);
}

TEST_F(GenCaseAdderTest, LoopBlockWord16HoldsInstanceP) {
  const hldb::GenBlock *const word16 = getWord16();
  ASSERT_NE(word16, nullptr) << "begin:word16 ... end";
  EXPECT_EQ(word16->getName(), std::string_view("word16"));
  const hldb::RefInstance *const p = hldb::findByName<hldb::RefInstance>("p", word16->getRefInstances());
  ASSERT_NE(p, nullptr) << "sms_08b216t0 p(...)";
  ASSERT_NE(p->getTypespec(), nullptr);
  const hldb::ModuleTypespec *const mt = p->getTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(mt, nullptr);
  EXPECT_EQ(mt->getDefName(), std::string_view("sms_08b216t0"));
  ASSERT_NE(p->getArguments(), nullptr);
  EXPECT_EQ(p->getArguments()->size(), 12u) << "12 named port connections";
}

TEST_F(GenCaseAdderTest, CallsReachTaskOfInstanceThroughBlockArray) {
  const hldb::GenBlock *const memory = getMemory();
  ASSERT_NE(memory, nullptr);
  const hldb::GenBlock *const word16 = getWord16();
  ASSERT_NE(word16, nullptr);
  const hldb::RefInstance *const p = hldb::findByName<hldb::RefInstance>("p", word16->getRefInstances());
  ASSERT_NE(p, nullptr);
  const hldb::Module *const sms = getModule("sms_08b216t0");
  ASSERT_NE(sms, nullptr);
  const hldb::Task *const smsRead = hldb::findByName<hldb::Task>("read_mem", sms->getTaskFuncs());
  ASSERT_NE(smsRead, nullptr);

  const hldb::Task *const t = hldb::findByName<hldb::Task>("read_mem", memory->getTaskFuncs());
  ASSERT_NE(t, nullptr);
  const hldb::Begin *const body = t->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr) << "begin ... end";
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 4u);
  const char *const decompiles[] = {"word16[3].p", "word16[2].p", "word16[1].p", "word16[0].p"};
  for (size_t k = 0; k < 4; ++k) {
    const hldb::TaskCall *const call = any_cast<hldb::TaskCall>(body->getStmts()->at(k));
    ASSERT_NE(call, nullptr) << decompiles[k];
    EXPECT_EQ(call->getName(), std::string_view("read_mem"));
    EXPECT_EQ(call->getTaskFunc(), smsRead) << decompiles[k] << ".read_mem";
    const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
    ASSERT_NE(prefix, nullptr) << decompiles[k];
    EXPECT_EQ(prefix->getDecompile(), std::string_view(decompiles[k]));
    EXPECT_EQ(prefix->getName(), std::string_view("p"));
    ASSERT_NE(prefix->getPathElems(), nullptr);
    ASSERT_EQ(prefix->getPathElems()->size(), 2u) << decompiles[k];
    const hldb::BitSelect *const sel = any_cast<hldb::BitSelect>(prefix->getPathElems()->at(0));
    ASSERT_NE(sel, nullptr) << decompiles[k];
    EXPECT_EQ(hldb::getActual(sel->getPrefix()), word16) << decompiles[k];
    EXPECT_EQ(hldb::getActual(prefix->getPathElems()->at(1)), p) << decompiles[k];
  }
}

TEST_F(GenCaseAdderTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
