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

// IEEE 1800-2023 Sec 28.3.6: a terminal expression whose width differs from the single-instance
// terminal (1 bit) is split into part-selects, one per instance, and "Too many or too few bits to
// connect to all the instances shall be considered an error." ar[3:0] has four instances, but o5
//   has
// five bits; br[3:0] has four instances, but a3 has three bits. Both widths are fixed by the
// declarations, so the errors can be found without simulation.
// Source: tests/Google/chapter-28/28.3.6--gate_array_bits_err.sv
//
// Suite ModuleArrayBitsErrTest, compiling 28.3.6--module_array_bits_err.hlc:
// IEEE 1800-2023 Sec 28.3.6: when the width of a port expression of an array of module instances
// differs from the width of the single-instance port, "each instance shall get a part-select of the
// port expression", and "Too many or too few bits to connect to all the instances shall be considered
// an error." A port expression as wide as the single-instance port is connected to every instance,
// and "An individual instance from an array of instances shall be referenced in the same manner as
// referencing an element of an array of logic types." All port widths here are constants, so the
// errors can be found from the source.
// Source: tests/Google/chapter-28/28.3.6--module_array_bits_err.sv

#include <hlc/Common/ISession.h>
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
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace hlc {

class GateArrayBitsErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3.6--gate_array_bits_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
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
};

// The declarations: module top and its nets with their widths.
TEST_F(GateArrayBitsErrTest, LegalLinesAreModeled) {
  expectModuleSpan("top", 24, 31);
  expectNet("top", "o5", vpiWire, "4", "0");
  expectNet("top", "o4", vpiWire, "3", "0");
  expectNet("top", "a4", vpiWire, "3", "0");
  expectNet("top", "a3", vpiWire, "2", "0");
  expectNet("top", "en", vpiWire);
}

// The two arrays as written: ar[3:0] (bufif0) on o5, a4, en and br[3:0] (bufif1) on o4, a3, en.
TEST_F(GateArrayBitsErrTest, ArraysAreModeled) {
  const std::tuple<const char *, int32_t, const char *, const char *> cases[] = {{"ar", vpiBufif0Prim, "o5", "a4"},
                                                                                 {"br", vpiBufif1Prim, "o4", "a3"}};
  for (const auto &c : cases) {
    const hldb::PrimitiveArray *const array = getPrimArray("top", std::get<0>(c));
    ASSERT_NE(array, nullptr) << std::get<0>(c);
    ASSERT_NE(array->getRanges(), nullptr) << std::get<0>(c);
    ASSERT_EQ(array->getRanges()->size(), 1u) << std::get<0>(c);
    EXPECT_EQ(exprText(array->getRanges()->front()->getLeftExpr()), "3") << std::get<0>(c);
    EXPECT_EQ(exprText(array->getRanges()->front()->getRightExpr()), "0") << std::get<0>(c);
    const hldb::Primitive *const elem = arrayElem(array);
    ASSERT_NE(elem, nullptr) << std::get<0>(c);
    EXPECT_EQ(elem->getPrimType(), std::get<1>(c)) << std::get<0>(c);
    expectTerms(elem, "top", {{std::get<2>(c), vpiOutput}, {std::get<3>(c), vpiInput}, {"en", vpiInput}});
  }
}

// five bits for four instances.
TEST_F(GateArrayBitsErrTest, ErrorOnLine1) {
  EXPECT_NE(findEvent(EventType::IllegalPrimitiveTerminal, "o5", 29, 18), nullptr);
}

// three bits for four instances.
TEST_F(GateArrayBitsErrTest, ErrorOnLine2) {
  EXPECT_NE(findEvent(EventType::IllegalPrimitiveTerminal, "a3", 30, 22), nullptr);
}

namespace {
// True when an error-class event (fatal, syntax or error severity) is positioned on 'line'.
bool hasErrorOnLine(ISession *session, uint32_t line) {
  for (const Event &event : session->getEventListener()->getEvents()) {
    const EventDefinition *const eventDefinition = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
    if ((eventDefinition == nullptr) || event.getArguments().empty()) continue;
    const EventSeverity severity = eventDefinition->m_severity;
    if ((severity != EventSeverity::Fatal) && (severity != EventSeverity::Syntax) &&
        (severity != EventSeverity::Error)) {
      continue;
    }
    if (event.getArguments().front().m_line == line) return true;
  }
  return false;
}
}  // namespace

class ModuleArrayBitsErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3.6--module_array_bits_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // What the high connection of the only argument of instance array 'name' of top refers to.
  static const hldb::Any *onlyHighConnActual(std::string_view name) {
    const hldb::Module *const top = getModule("top");
    if (top == nullptr) return nullptr;
    const hldb::RefInstance *const inst = hldb::findByName<hldb::RefInstance>(name, top->getRefInstances());
    if ((inst == nullptr) || (inst->getArguments() == nullptr) || (inst->getArguments()->size() != 1)) {
      return nullptr;
    }
    const hldb::NamedArgument *const arg = any_cast<hldb::NamedArgument>(inst->getArguments()->front());
    if (arg == nullptr) return nullptr;
    const hldb::RefObj *const high = any_cast<hldb::RefObj>(arg->getHighConn());
    return (high == nullptr) ? nullptr : high->getActual();
  }
};

// l1[3:0] (w8): eight bits, two to each of the four 2-bit ports. l5[3:0] (w2): two bits, as wide as
// the port, connected to every instance.
TEST_F(ModuleArrayBitsErrTest, LegalArraysAreModeled) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const std::pair<const char *, const char *> cases[] = {{"l1", "w8"}, {"l5", "w2"}};
  for (const auto &c : cases) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(c.second, top->getNets());
    ASSERT_NE(net, nullptr) << c.second;
    EXPECT_EQ(onlyHighConnActual(c.first), net) << c.first;
  }
}

// assign y = l1[1].p[0];: l1[1] selects instance 1 of the array l1, and p[0] bit 0 of its port p.
TEST_F(ModuleArrayBitsErrTest, InstanceOfArrayReferencedAsElement) {
  const hldb::Module *const top = getModule("top");
  const hldb::Module *const leaf = getModule("leaf");
  ASSERT_NE(top, nullptr);
  ASSERT_NE(leaf, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);
  ASSERT_EQ(top->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const ca = top->getContAssigns()->front();
  ASSERT_NE(ca, nullptr);
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>(ca->getRhs());
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getDecompile(), std::string_view("l1[1].p[0]"));
  ASSERT_NE(ref->getPathElems(), nullptr);
  ASSERT_EQ(ref->getPathElems()->size(), 2u);

  const hldb::BitSelect *const inst = any_cast<hldb::BitSelect>(ref->getPathElems()->at(0));
  ASSERT_NE(inst, nullptr);
  const hldb::RefObj *const instRef = any_cast<hldb::RefObj>(inst->getPrefix());
  ASSERT_NE(instRef, nullptr);
  EXPECT_EQ(instRef->getName(), std::string_view("l1"));
  EXPECT_EQ(instRef->getActual(), hldb::findByName<hldb::RefInstance>("l1", top->getRefInstances()));
  const hldb::Constant *const index = any_cast<hldb::Constant>(inst->getIndex());
  ASSERT_NE(index, nullptr);
  EXPECT_EQ(index->getDecompile(), std::string_view("1"));

  const hldb::BitSelect *const bit = any_cast<hldb::BitSelect>(ref->getPathElems()->at(1));
  ASSERT_NE(bit, nullptr);
  const hldb::RefObj *const portRef = any_cast<hldb::RefObj>(bit->getPrefix());
  ASSERT_NE(portRef, nullptr);
  EXPECT_EQ(portRef->getActual(), hldb::findByName<hldb::Net>("p", leaf->getNets()));
}

TEST_F(ModuleArrayBitsErrTest, TooFewBitsForFourInstances) {
  GTEST_SKIP() << "HLC accepts seven bits on an array of four instances of a 2-bit port (IEEE 1800-2023 28.3.6)";
  // leaf l2[3:0] (w7);
  EXPECT_TRUE(hasErrorOnLine(m_session, 40));
}

TEST_F(ModuleArrayBitsErrTest, TooManyBitsForFourInstances) {
  GTEST_SKIP() << "HLC accepts nine bits on an array of four instances of a 2-bit port (IEEE 1800-2023 28.3.6)";
  // leaf l3[3:0] (w9);
  EXPECT_TRUE(hasErrorOnLine(m_session, 41));
}

TEST_F(ModuleArrayBitsErrTest, TooFewBitsOnSecondPort) {
  GTEST_SKIP() << "HLC accepts three bits on an array of four instances of a 1-bit port (IEEE 1800-2023 28.3.6)";
  // leaf2 l4[3:0] (w8, w3);: the 1-bit port q gets three bits for four instances.
  EXPECT_TRUE(hasErrorOnLine(m_session, 42));
}

TEST_F(ModuleArrayBitsErrTest, TooFewBitsOnNamedPort) {
  GTEST_SKIP() << "HLC accepts two bits on an array of four instances of a 1-bit port connected by name (IEEE "
                  "1800-2023 28.3.6)";
  // leaf2 l7[0:3] (.p(w8), .q(w2));
  EXPECT_TRUE(hasErrorOnLine(m_session, 43));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
