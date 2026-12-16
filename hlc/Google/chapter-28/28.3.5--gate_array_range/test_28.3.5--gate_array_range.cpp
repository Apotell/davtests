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

// IEEE 1800-2023 Sec 28.3.5: "the instance name shall be followed by the range specification",
// [lhi:rhi] gives abs(lhi-rhi)+1 instances; neither bound needs to be zero, lhi need not be larger
// than rhi, and equal bounds give one instance. LRM examples: nand #2 t_nand[0:7](...);
// nand #2 x_nand[0:3](...), y_nand[4:7](...); Sec 28.3.6 Example 1: nand #2 nand_array[1:4](...).
// Checked: each array is a primitive array of the module (Sec 37 object model: module -> primitive
// array) with its name, its range bounds as written, the element's gate type and delay; in an
// elaborated model, the number of instances.
// Source: tests/Google/chapter-28/28.3.5--gate_array_range.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/any.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/bit_typespec.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/delay_control.h>
#include <hldb/delay_term.h>
#include <hldb/design.h>
#include <hldb/foreach_stmt.h>
#include <hldb/function.h>
#include <hldb/gate.h>
#include <hldb/gate_array.h>
#include <hldb/initial.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/prim_term.h>
#include <hldb/primitive.h>
#include <hldb/primitive_array.h>
#include <hldb/range.h>
#include <hldb/real_typespec.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/switch_array.h>
#include <hldb/switch_tran.h>
#include <hldb/typedef.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace hlc {

class GateArrayRangeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3.5--gate_array_range.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  static const hldb::Design *design() { return m_design; }

  static constexpr std::string_view kNotElaborated =
      "checked only in an elaborated model: HLC builds a definition model, without instances";

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // Net, variable or port 'name' declared in module 'mod'.
  static const hldb::Any *getDecl(std::string_view mod, std::string_view name) {
    const hldb::Module *const m = getModule(mod);
    if (m == nullptr) return nullptr;
    if (const hldb::Net *const n = hldb::findByName<hldb::Net>(name, m->getNets())) return n;
    if (const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, m->getVariables())) return v;
    return hldb::findByName<hldb::Port>(name, m->getPorts());
  }

  // Strips every select and returns what the innermost reference is bound to.
  static const hldb::Any *rootActual(const hldb::Any *expr) {
    while (expr != nullptr) {
      if (const hldb::Select *const sel = any_cast<hldb::Select>(expr)) {
        expr = sel->getPrefix();
        continue;
      }
      if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return ref->getActual();
      return nullptr;
    }
    return nullptr;
  }

  // Named gate or switch instance 'name' of module 'mod'.
  static const hldb::Primitive *getPrim(std::string_view mod, std::string_view name) {
    const hldb::Module *const m = getModule(mod);
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Primitive>(name, m->getPrimitives());
  }

  // The unnamed instance of primitive type 'primType' in 'mod' whose first terminal refers to 'first'.
  static const hldb::Primitive *getUnnamedPrim(std::string_view mod, int32_t primType, std::string_view first) {
    const hldb::Module *const m = getModule(mod);
    if ((m == nullptr) || (m->getPrimitives() == nullptr)) return nullptr;
    const hldb::Any *const decl = getDecl(mod, first);
    for (const hldb::Primitive *const p : *m->getPrimitives()) {
      if (!p->getName().empty() || (p->getPrimType() != primType)) continue;
      if ((p->getPrimTerms() == nullptr) || p->getPrimTerms()->empty()) continue;
      if (rootActual(p->getPrimTerms()->front()->getExpr()) == decl) return p;
    }
    return nullptr;
  }

  // Array of gate or switch instances 'name' of module 'mod'.
  static const hldb::PrimitiveArray *getPrimArray(std::string_view mod, std::string_view name) {
    const hldb::Module *const m = getModule(mod);
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::PrimitiveArray>(name, m->getPrimitiveArrays());
  }

  // The primitive that describes the elements of 'array'.
  static const hldb::Primitive *arrayElem(const hldb::PrimitiveArray *array) {
    if (array == nullptr) return nullptr;
    if (const hldb::GateArray *const g = any_cast<hldb::GateArray>(array)) {
      if (g->getGate() != nullptr) return g->getGate();
    }
    if (const hldb::SwitchArray *const s = any_cast<hldb::SwitchArray>(array)) {
      if (s->getSwitchTran() != nullptr) return s->getSwitchTran();
    }
    if ((array->getPrimitives() != nullptr) && !array->getPrimitives()->empty()) return array->getPrimitives()->front();
    return nullptr;
  }

  // Text of a constant, a reference, or a min:typ:max expression.
  static std::string exprText(const hldb::Any *expr) {
    if (const hldb::Constant *const c = any_cast<hldb::Constant>(expr)) return std::string(c->getDecompile());
    if (const hldb::RefObj *const r = any_cast<hldb::RefObj>(expr)) return std::string(r->getName());
    if (const hldb::Operation *const op = any_cast<hldb::Operation>(expr)) {
      if ((op->getOpType() == vpiMinTypMaxOp) && (op->getOperands() != nullptr)) {
        std::string text;
        for (const hldb::Any *const o : *op->getOperands()) text += (text.empty() ? "" : ":") + exprText(o);
        return text;
      }
    }
    return "?";
  }

  // The delay expressions of a primitive, as text, in order.
  static std::vector<std::string> delays(const hldb::Primitive *p) {
    std::vector<std::string> result;
    if ((p == nullptr) || (p->getDelays() == nullptr)) return result;
    for (const hldb::Any *const d : *p->getDelays()) result.emplace_back(exprText(d));
    return result;
  }

  // Terminals of 'p' in order: the declaration each refers to (empty name: not checked) and its direction.
  static void expectTerms(const hldb::Primitive *p, std::string_view mod,
                          const std::vector<std::pair<std::string_view, int32_t>> &terms) {
    ASSERT_NE(p, nullptr);
    ASSERT_NE(p->getPrimTerms(), nullptr) << p->getName();
    ASSERT_EQ(p->getPrimTerms()->size(), terms.size()) << p->getName();
    for (size_t i = 0; i < terms.size(); ++i) {
      const hldb::PrimTerm *const term = p->getPrimTerms()->at(i);
      EXPECT_EQ(term->getTermIndex(), static_cast<int32_t>(i)) << p->getName() << " terminal " << i;
      EXPECT_EQ(term->getDirection(), terms[i].second) << p->getName() << " terminal " << i;
      if (!terms[i].first.empty()) {
        const hldb::Any *const decl = getDecl(mod, terms[i].first);
        ASSERT_NE(decl, nullptr) << terms[i].first;
        EXPECT_EQ(rootActual(term->getExpr()), decl) << p->getName() << " terminal " << i;
      }
    }
  }

  // The values of a net or continuous-assignment delay, as text: a list of values, or a single value.
  static std::vector<std::string> delayList(const hldb::Any *expr) {
    std::vector<std::string> result;
    if (expr == nullptr) return result;
    if (const hldb::DelayTerm *const dt = any_cast<hldb::DelayTerm>(expr)) {
      if (dt->getValues() != nullptr) {
        for (const hldb::Any *const v : *dt->getValues()) result.emplace_back(exprText(v));
      }
      return result;
    }
    if (const hldb::Operation *const op = any_cast<hldb::Operation>(expr)) {
      if ((op->getOpType() == vpiListOp) && (op->getOperands() != nullptr)) {
        for (const hldb::Any *const o : *op->getOperands()) result.emplace_back(exprText(o));
        return result;
      }
    }
    result.emplace_back(exprText(expr));
    return result;
  }

  // The continuous assignment (or net declaration assignment) of module 'mod' whose left side is 'lhs'.
  static const hldb::ContAssign *getAssign(std::string_view mod, std::string_view lhs) {
    const hldb::Module *const m = getModule(mod);
    const hldb::Any *const decl = getDecl(mod, lhs);
    if ((m == nullptr) || (decl == nullptr)) return nullptr;
    if (m->getContAssigns() != nullptr) {
      for (const hldb::ContAssign *const ca : *m->getContAssigns()) {
        if (rootActual(ca->getLhs()) == decl) return ca;
      }
    }
    if (const hldb::Net *const n = any_cast<hldb::Net>(decl)) {
      if ((n->getContAssigns() != nullptr) && !n->getContAssigns()->empty()) return n->getContAssigns()->front();
    }
    return nullptr;
  }

  // 'expr' refers (through any selects) to the declaration 'name' of module 'mod', which must exist.
  static ::testing::AssertionResult refersTo(const hldb::Any *expr, std::string_view mod, std::string_view name) {
    const hldb::Any *const decl = getDecl(mod, name);
    if (decl == nullptr) return ::testing::AssertionFailure() << "no declaration '" << name << "' in " << mod;
    if (rootActual(expr) != decl) return ::testing::AssertionFailure() << "does not refer to '" << name << "'";
    return ::testing::AssertionSuccess();
  }

  // Module 'mod' exists and spans the lines 'first' (module header) to 'last' (endmodule).
  static void expectModuleSpan(std::string_view mod, uint32_t first, uint32_t last) {
    const hldb::Module *const m = getModule(mod);
    ASSERT_NE(m, nullptr) << mod;
    EXPECT_EQ(m->getStartLine(), first) << mod;
    EXPECT_EQ(m->getEndLine(), last) << mod;
  }

  // Net 'name' of module 'mod' has net type 'netType' and, if 'left' is not empty, the range [left:right].
  static void expectNet(std::string_view mod, std::string_view name, int32_t netType, std::string_view left = "",
                        std::string_view right = "") {
    const hldb::Net *const n = any_cast<hldb::Net>(getDecl(mod, name));
    ASSERT_NE(n, nullptr) << name;
    EXPECT_EQ(n->getNetType(), netType) << name;
    if (left.empty()) return;
    const hldb::Typespec *const ts = (n->getTypespec() == nullptr) ? nullptr : n->getTypespec()->getActual();
    const hldb::LogicTypespec *const lt = any_cast<hldb::LogicTypespec>(ts);
    ASSERT_NE(lt, nullptr) << name;
    ASSERT_NE(lt->getRanges(), nullptr) << name;
    ASSERT_EQ(lt->getRanges()->size(), 1u) << name;
    EXPECT_EQ(exprText(lt->getRanges()->front()->getLeftExpr()), left) << name;
    EXPECT_EQ(exprText(lt->getRanges()->front()->getRightExpr()), right) << name;
  }

  // True if an error (or worse) is reported on 'line' of the source under test.
  static bool errorOnLine(uint32_t line) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Error)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "28.3.5--gate_array_range.sv") &&
            (loc.m_line == line)) {
          return true;
        }
      }
    }
    return false;
  }

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

struct ArrayCase {
  const char *m_name;
  const char *m_left;
  const char *m_right;
  int32_t m_primType;
  size_t m_size;
};

static const std::vector<ArrayCase> &arrays() {
  static const std::vector<ArrayCase> kArrays = {
      {"t_nand", "0", "7", vpiNandPrim, 8}, {"x_nand", "0", "3", vpiNandPrim, 4},
      {"y_nand", "4", "7", vpiNandPrim, 4}, {"nand_array", "1", "4", vpiNandPrim, 4},
      {"rev", "3", "0", vpiBufPrim, 4},     {"one", "5", "5", vpiNotPrim, 1},
      {"sw", "1", "0", vpiTranif1Prim, 2}};
  return kArrays;
}

// CHK1-CHK6: each array has its name and its range bounds as written.
TEST_F(GateArrayRangeTest, ArrayRanges) {
  for (const ArrayCase &c : arrays()) {
    const hldb::PrimitiveArray *const array = getPrimArray("top", c.m_name);
    ASSERT_NE(array, nullptr) << c.m_name;
    ASSERT_NE(array->getRanges(), nullptr) << c.m_name;
    ASSERT_EQ(array->getRanges()->size(), 1u) << c.m_name;
    const hldb::Range *const range = array->getRanges()->front();
    EXPECT_EQ(exprText(range->getLeftExpr()), c.m_left) << c.m_name;
    EXPECT_EQ(exprText(range->getRightExpr()), c.m_right) << c.m_name;
  }
}

// CHK1-CHK6: the elements have the gate type of the declaration.
TEST_F(GateArrayRangeTest, ElementTypes) {
  for (const ArrayCase &c : arrays()) {
    const hldb::Primitive *const elem = arrayElem(getPrimArray("top", c.m_name));
    ASSERT_NE(elem, nullptr) << c.m_name;
    EXPECT_EQ(elem->getPrimType(), c.m_primType) << c.m_name;
  }
}

// CHK6: an array of switches is an array of switches; the others are arrays of gates.
TEST_F(GateArrayRangeTest, ArrayKinds) {
  for (const ArrayCase &c : arrays()) {
    const hldb::PrimitiveArray *const array = getPrimArray("top", c.m_name);
    ASSERT_NE(array, nullptr) << c.m_name;
    EXPECT_EQ(array->getAnyType(),
              (c.m_primType == vpiTranif1Prim) ? hldb::AnyType::SwitchArray : hldb::AnyType::GateArray)
        << c.m_name;
  }
}

// CHK1-CHK3: the delay #2 applies to the instances of each nand array.
TEST_F(GateArrayRangeTest, NandArrayDelays) {
  for (const char *const name : {"t_nand", "x_nand", "y_nand", "nand_array"}) {
    EXPECT_EQ(delays(arrayElem(getPrimArray("top", name))), std::vector<std::string>({"2"})) << name;
  }
}

// CHK1-CHK5: the terminals of each gate array are the nets as written.
TEST_F(GateArrayRangeTest, ArrayTerminals) {
  expectTerms(arrayElem(getPrimArray("top", "t_nand")), "top", {{"o8", vpiOutput}, {"a8", vpiInput}, {"b8", vpiInput}});
  expectTerms(arrayElem(getPrimArray("top", "x_nand")), "top",
              {{"o4a", vpiOutput}, {"a4", vpiInput}, {"b4", vpiInput}});
  expectTerms(arrayElem(getPrimArray("top", "y_nand")), "top",
              {{"o4b", vpiOutput}, {"a4", vpiInput}, {"b4", vpiInput}});
  expectTerms(arrayElem(getPrimArray("top", "nand_array")), "top",
              {{"o4c", vpiOutput}, {"a4", vpiInput}, {"b4", vpiInput}});
  expectTerms(arrayElem(getPrimArray("top", "rev")), "top", {{"o4d", vpiOutput}, {"a4", vpiInput}});
  expectTerms(arrayElem(getPrimArray("top", "one")), "top", {{"o1", vpiOutput}, {"a1", vpiInput}});
}

// CHK6: the terminals of the switch array sw (directions: see the bidirectional-terminal tests of 28.8).
TEST_F(GateArrayRangeTest, SwitchArrayTerminals) {
  const hldb::Primitive *const sw = arrayElem(getPrimArray("top", "sw"));
  ASSERT_NE(sw, nullptr);
  ASSERT_NE(sw->getPrimTerms(), nullptr);
  ASSERT_EQ(sw->getPrimTerms()->size(), 3u);
  EXPECT_TRUE(refersTo(sw->getPrimTerms()->at(0)->getExpr(), "top", "io1"));
  EXPECT_TRUE(refersTo(sw->getPrimTerms()->at(1)->getExpr(), "top", "io2"));
  EXPECT_TRUE(refersTo(sw->getPrimTerms()->at(2)->getExpr(), "top", "en"));
}

// The nets of the module, with their widths.
TEST_F(GateArrayRangeTest, Nets) {
  for (const char *const name : {"o8", "a8", "b8"}) expectNet("top", name, vpiWire, "7", "0");
  for (const char *const name : {"o4a", "o4b", "o4c", "o4d", "a4", "b4"}) expectNet("top", name, vpiWire, "3", "0");
  for (const char *const name : {"o1", "a1", "io1", "io2", "en"}) expectNet("top", name, vpiWire);
}

// CHK1-CHK6: a [lhi:rhi] range gives abs(lhi-rhi)+1 instances (only in an elaborated model).
TEST_F(GateArrayRangeTest, InstanceCounts) {
  if (!m_design->getElaborated()) GTEST_SKIP() << kNotElaborated;
  for (const ArrayCase &c : arrays()) {
    const hldb::PrimitiveArray *const array = getPrimArray("top", c.m_name);
    ASSERT_NE(array, nullptr) << c.m_name;
    ASSERT_NE(array->getPrimitives(), nullptr) << c.m_name;
    EXPECT_EQ(array->getPrimitives()->size(), c.m_size) << c.m_name;
  }
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(GateArrayRangeTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
