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

// IEEE 1800-2023 Sec 27.5, Example 2: a parameterized multiplier. An if-generate in a generate
// region picks block mult holding 'CLA_multiplier #(a_width,b_width) u1(a, b, product);' when
// either width is below 8, and otherwise block mult holding the WALLACE_multiplier instance u1;
// both alternatives may be named mult because at most one is instantiated. product_width is a
// localparam ("cannot be modified directly with the defparam statement or the module instance
// statement #").
// Source: tests/Google/chapter-27/27.5--gen_if_multiplier.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class GenIfMultiplierTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_if_multiplier.hlc"}); }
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

  static const hldb::GenIfElse *getIf() {
    const hldb::GenRegion *const region = genStmt<hldb::GenRegion>("multiplier", 0);
    if ((region == nullptr) || (region->getStmts() == nullptr) || (region->getStmts()->size() != 1)) return nullptr;
    return any_cast<hldb::GenIfElse>(region->getStmts()->at(0));
  }

  // Block mult holding instance u1 of 'module', parameters overridden in order by
  // a_width and b_width of module multiplier, ports connected in order to a, b, product.
  static void checkMult(const hldb::GenBlock *block, std::string_view module) {
    ASSERT_NE(block, nullptr) << module;
    EXPECT_EQ(block->getName(), std::string_view("mult"));
    const hldb::RefInstance *const u1 = hldb::findByName<hldb::RefInstance>("u1", block->getRefInstances());
    ASSERT_NE(u1, nullptr) << module;
    ASSERT_NE(u1->getTypespec(), nullptr);
    const hldb::ModuleTypespec *const mt = u1->getTypespec()->getActual<hldb::ModuleTypespec>();
    ASSERT_NE(mt, nullptr);
    EXPECT_EQ(mt->getDefName(), module);
    const hldb::Module *const m = getModule("multiplier");
    ASSERT_NE(m, nullptr);
    ASSERT_NE(mt->getParamAssigns(), nullptr) << module;
    ASSERT_EQ(mt->getParamAssigns()->size(), 2u) << module;
    const char *const params[] = {"a_width", "b_width"};
    for (size_t k = 0; k < 2; ++k) {
      const hldb::ParamAssign *const pa = mt->getParamAssigns()->at(k);
      EXPECT_FALSE(pa->getConnByName()) << module << " #(a_width,b_width) is an ordered list";
      EXPECT_EQ(rootActual(pa->getRhs()), hldb::findByName<hldb::Parameter>(params[k], m->getParameters()))
          << module << " override " << k;
    }
    ASSERT_NE(u1->getArguments(), nullptr) << module;
    EXPECT_EQ(u1->getArguments()->size(), 3u) << module << " u1(a, b, product)";
  }
};

TEST_F(GenIfMultiplierTest, ProductWidthIsLocalparam) {
  const hldb::Module *const m = getModule("multiplier");
  ASSERT_NE(m, nullptr);
  const hldb::Parameter *const pw = hldb::findByName<hldb::Parameter>("product_width", m->getParameters());
  ASSERT_NE(pw, nullptr);
  EXPECT_TRUE(pw->getLocalParam());
  const hldb::Operation *const add = pw->getExpr<hldb::Operation>();
  ASSERT_NE(add, nullptr);
  EXPECT_EQ(add->getOpType(), vpiAddOp);
}

TEST_F(GenIfMultiplierTest, ConditionIsLogicalOr) {
  const hldb::GenIfElse *const gie = getIf();
  ASSERT_NE(gie, nullptr);
  const hldb::Operation *const lor = gie->getCondition<hldb::Operation>();
  ASSERT_NE(lor, nullptr);
  EXPECT_EQ(lor->getOpType(), vpiLogOrOp);
}

TEST_F(GenIfMultiplierTest, ThenBlockInstantiatesClaMultiplier) {
  const hldb::GenIfElse *const gie = getIf();
  ASSERT_NE(gie, nullptr);
  checkMult(gie->getStmt<hldb::GenBlock>(), "CLA_multiplier");
}

TEST_F(GenIfMultiplierTest, ElseBlockInstantiatesWallaceMultiplier) {
  const hldb::GenIfElse *const gie = getIf();
  ASSERT_NE(gie, nullptr);
  checkMult(gie->getElseStmt<hldb::GenBlock>(), "WALLACE_multiplier");
}

TEST_F(GenIfMultiplierTest, SubmoduleHeaders) {
  for (const char *const name : {"CLA_multiplier", "WALLACE_multiplier"}) {
    const hldb::Module *const sub = getModule(name);
    ASSERT_NE(sub, nullptr) << name;
    expectParam(sub->getParameters(), "a_width", "8", false);
    expectParam(sub->getParameters(), "b_width", "8", false);
    expectPorts(name, {{"a", vpiInput}, {"b", vpiInput}, {"product", vpiOutput}});
  }
}

TEST_F(GenIfMultiplierTest, MultiplierHeader) {
  const hldb::Module *const m = getModule("multiplier");
  ASSERT_NE(m, nullptr);

  expectParam(m->getParameters(), "a_width", "8", false);
  expectParam(m->getParameters(), "b_width", "8", false);
  expectPorts("multiplier", {{"a", vpiInput}, {"b", vpiInput}, {"product", vpiOutput}});
}

TEST_F(GenIfMultiplierTest, ConditionOperands) {
  const hldb::Module *const m = getModule("multiplier");
  ASSERT_NE(m, nullptr);

  const hldb::GenIfElse *const gie = getIf();
  ASSERT_NE(gie, nullptr);
  const hldb::Operation *const lor = gie->getCondition<hldb::Operation>();
  ASSERT_NE(lor, nullptr);
  ASSERT_NE(lor->getOperands(), nullptr);
  ASSERT_EQ(lor->getOperands()->size(), 2u);
  const char *const params[] = {"a_width", "b_width"};
  for (size_t k = 0; k < 2; ++k) {
    const hldb::Operation *const lt = any_cast<hldb::Operation>(lor->getOperands()->at(k));
    ASSERT_NE(lt, nullptr) << params[k] << " < 8";
    EXPECT_EQ(lt->getOpType(), vpiLtOp);
    ASSERT_NE(lt->getOperands(), nullptr);
    ASSERT_EQ(lt->getOperands()->size(), 2u);
    EXPECT_EQ(rootActual(lt->getOperands()->at(0)), hldb::findByName<hldb::Parameter>(params[k], m->getParameters()));
    const hldb::Constant *const eight = any_cast<hldb::Constant>(lt->getOperands()->at(1));
    ASSERT_NE(eight, nullptr);
    EXPECT_EQ(eight->getDecompile(), std::string_view("8"));
  }
}

TEST_F(GenIfMultiplierTest, InstancesConnectToMultiplierPorts) {
  const hldb::Module *const m = getModule("multiplier");
  ASSERT_NE(m, nullptr);

  const hldb::GenIfElse *const gie = getIf();
  ASSERT_NE(gie, nullptr);
  for (const hldb::GenBlock *const blk : {gie->getStmt<hldb::GenBlock>(), gie->getElseStmt<hldb::GenBlock>()}) {
    ASSERT_NE(blk, nullptr);
    const hldb::RefInstance *const u1 = hldb::findByName<hldb::RefInstance>("u1", blk->getRefInstances());
    ASSERT_NE(u1, nullptr);
    const char *const nets[] = {"a", "b", "product"};
    for (size_t k = 0; k < 3; ++k) {
      EXPECT_EQ(argActual(u1, k), hldb::findByName<hldb::Net>(nets[k], m->getNets())) << "u1 port " << k;
    }
  }
}

TEST_F(GenIfMultiplierTest, CompilesWithoutErrors) {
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
