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

// Tests for 6.9.1--logic_vector.sv (tags: 6.9.1)
//   module top();
//     logic [15:0] a;
//   endmodule
//
// What to check and why (IEEE 1800-2023 6.8 "Variable declarations",
// p.105, checked before any test code was written):
//   "data_declaration ::= [const] [var] [lifetime] data_type_or_implicit
//   list_of_variable_decl_assignments ;" with "integer_vector_type ::=
//   bit | logic | reg". "logic" is explicitly one of the keywords that
//   produces a variable_decl_assignment (a VARIABLE), and it never
//   appears in IEEE 1800-2023 6.7's net_type list (wire, tri, triand,
//   trior, trireg, tri0, tri1, uwire, wand, wor, supply0, supply1).
//   "logic [15:0] a;" declared directly in a module body (not as a port,
//   not given a net-type keyword) must therefore be a Variable, per this
//   grammar text, regardless of the fact that it is declared at module
//   scope.
//
// What is checked:
//   - module top exists, has exactly 1 Variable (not Net) named "a"
//   - "a" has no declaration-time value (plain declaration, no
//     initializer)
//   - "a" has a LogicTypespec (via RefTypespec), vpiVector=true (a range
//     was declared), and exactly 1 Range: left=15, right=0
//   - top has no processes, no continuous assignments
//   - compiler reports zero errors (this file is fully legal per 6.8)
//
// What is NOT checked and why:
//   - none: every corner above is fully structural and checkable without
//     simulation.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/typespec.h>
#include <hldb/range.h>
#include <hldb/ref_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <optional>
#include <string_view>

namespace hlc {

class LogicVectorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.9.1--logic_vector.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

TEST_F(LogicVectorTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(LogicVectorTest, ModuleHasNoNetsAndOneVariableA) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getNets() == nullptr || top->getNets()->empty())
      << "'logic [15:0] a' declares no net-type keyword (IEEE 1800-2023 6.7) anywhere in this file";
  ASSERT_NE(top->getVariables(), nullptr)
      << "'logic [15:0] a' should be a Variable (IEEE 1800-2023 6.8: 'logic' is an "
         "integer_vector_type keyword); if this is null, hldb likely misclassified it as a Net";
  ASSERT_EQ(top->getVariables()->size(), 1u);
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", top->getVariables());
  ASSERT_NE(a, nullptr) << "Variable 'a' not found";
}

TEST_F(LogicVectorTest, VariableHasNoInitialValue) {
  // 'logic [15:0] a' -- no initializer, vpiValue is absent
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", top->getVariables());
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(a->getExpr(), nullptr);
}

TEST_F(LogicVectorTest, VariableHasLogicTypespec) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", top->getVariables());
  ASSERT_NE(a, nullptr);
  const hldb::RefTypespec *const rt = a->getTypespec<hldb::RefTypespec>();
  ASSERT_NE(rt, nullptr);
  EXPECT_NE(rt->getActual<hldb::LogicTypespec>(), nullptr);
}

TEST_F(LogicVectorTest, LogicTypespecIsVector) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", top->getVariables());
  ASSERT_NE(a, nullptr);
  const hldb::RefTypespec *const rt = a->getTypespec<hldb::RefTypespec>();
  ASSERT_NE(rt, nullptr);
  const hldb::LogicTypespec *const ls = rt->getActual<hldb::LogicTypespec>();
  ASSERT_NE(ls, nullptr);
  EXPECT_TRUE(ls->getVector());
}

TEST_F(LogicVectorTest, LogicTypespecHasOneRange) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", top->getVariables());
  ASSERT_NE(a, nullptr);
  const hldb::RefTypespec *const rt = a->getTypespec<hldb::RefTypespec>();
  ASSERT_NE(rt, nullptr);
  const hldb::LogicTypespec *const ls = rt->getActual<hldb::LogicTypespec>();
  ASSERT_NE(ls, nullptr);
  ASSERT_NE(ls->getRanges(), nullptr);
  EXPECT_EQ(ls->getRanges()->size(), 1u);
}

TEST_F(LogicVectorTest, RangeLeftIs15) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", top->getVariables());
  ASSERT_NE(a, nullptr);
  const hldb::RefTypespec *const rt = a->getTypespec<hldb::RefTypespec>();
  ASSERT_NE(rt, nullptr);
  const hldb::LogicTypespec *const ls = rt->getActual<hldb::LogicTypespec>();
  ASSERT_NE(ls, nullptr);
  ASSERT_NE(ls->getRanges(), nullptr);
  const hldb::Range *const range = ls->getRanges()->at(0);
  ASSERT_NE(range, nullptr);
  const hldb::Constant *const left = range->getLeftExpr<hldb::Constant>();
  ASSERT_NE(left, nullptr);
  EXPECT_EQ(left->getDecompile(), "15");
}

TEST_F(LogicVectorTest, RangeRightIs0) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", top->getVariables());
  ASSERT_NE(a, nullptr);
  const hldb::RefTypespec *const rt = a->getTypespec<hldb::RefTypespec>();
  ASSERT_NE(rt, nullptr);
  const hldb::LogicTypespec *const ls = rt->getActual<hldb::LogicTypespec>();
  ASSERT_NE(ls, nullptr);
  ASSERT_NE(ls->getRanges(), nullptr);
  const hldb::Range *const range = ls->getRanges()->at(0);
  ASSERT_NE(range, nullptr);
  const hldb::Constant *const right = range->getRightExpr<hldb::Constant>();
  ASSERT_NE(right, nullptr);
  EXPECT_EQ(right->getDecompile(), "0");
}

TEST_F(LogicVectorTest, NoProcesses) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getProcesses() == nullptr || top->getProcesses()->empty());
}

TEST_F(LogicVectorTest, NoContAssigns) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getContAssigns() == nullptr || top->getContAssigns()->empty());
}

TEST_F(LogicVectorTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// The variable `name` of module `module` and its resolved typespec.
static const hldb::Typespec *typespecOf(const hldb::Design *d, std::string_view module, std::string_view name) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>(module, d->getAllModules());
  if (m == nullptr) return nullptr;
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, m->getVariables());
  if ((v == nullptr) || (v->getTypespec() == nullptr)) return nullptr;
  return v->getTypespec()->getActual();
}

static uint64_t widthOf(const hldb::Design *d, std::string_view module, std::string_view name) {
  const std::optional<uint64_t> width = hldb::getBitWidth(typespecOf(d, module, name));
  return width.has_value() ? *width : 0;
}

// 6.9: reg, logic and bit without a range specification are 1 bit wide.
TEST_F(LogicVectorTest, ObjectWithoutRangeIsOneBit) {
  for (const char *const name : {"a", "b", "r"}) {
    ASSERT_NE(typespecOf(m_design, "vector_forms", name), nullptr) << name;
    EXPECT_EQ(widthOf(m_design, "vector_forms", name), 1u) << name;
  }
}

// 6.9.1: the bounds may be negative or ascending ("logic [-1:4] b; // a 6-bit vector").
TEST_F(LogicVectorTest, NegativeAscendingBoundsGiveSixBits) {
  ASSERT_NE(typespecOf(m_design, "vector_forms", "neg"), nullptr);
  EXPECT_EQ(widthOf(m_design, "vector_forms", "neg"), 6u);
}

// 6.9.1: a vector declared signed is signed; a vector is unsigned otherwise.
TEST_F(LogicVectorTest, SignedVectorIsSigned) {
  const hldb::Typespec *const sr = typespecOf(m_design, "vector_forms", "sr");
  ASSERT_NE(sr, nullptr);
  EXPECT_TRUE(hldb::getSigned(sr));
  EXPECT_EQ(widthOf(m_design, "vector_forms", "sr"), 4u);
  const hldb::Typespec *const neg = typespecOf(m_design, "vector_forms", "neg");
  ASSERT_NE(neg, nullptr);
  EXPECT_FALSE(hldb::getSigned(neg));
}

// 6.9.1: an implementation supports vectors of at least 65536 bits.
TEST_F(LogicVectorTest, VectorOf65536Bits) {
  ASSERT_NE(typespecOf(m_design, "vector_forms", "big"), nullptr);
  EXPECT_EQ(widthOf(m_design, "vector_forms", "big"), 65536u);
}

// 6.11.2, Table 6-8: the width and the 2-state or 4-state kind of each integer type.
TEST_F(LogicVectorTest, IntegerTypesHaveTheirWidthAndKind) {
  struct Expected {
    const char *m_name;
    hldb::AnyType m_type;
    uint64_t m_width;
  };
  for (const Expected &e : {Expected{"si", hldb::AnyType::ShortIntTypespec, 16},
                            Expected{"i", hldb::AnyType::IntTypespec, 32},
                            Expected{"li", hldb::AnyType::LongIntTypespec, 64},
                            Expected{"by", hldb::AnyType::ByteTypespec, 8},
                            Expected{"ig", hldb::AnyType::IntegerTypespec, 32},
                            Expected{"t", hldb::AnyType::TimeTypespec, 64},
                            Expected{"bv", hldb::AnyType::BitTypespec, 4},
                            Expected{"lv", hldb::AnyType::LogicTypespec, 4},
                            Expected{"rv", hldb::AnyType::LogicTypespec, 4}}) {
    const hldb::Typespec *const ts = typespecOf(m_design, "integer_types", e.m_name);
    ASSERT_NE(ts, nullptr) << e.m_name;
    EXPECT_EQ(ts->getAnyType(), e.m_type) << e.m_name;
    EXPECT_EQ(widthOf(m_design, "integer_types", e.m_name), e.m_width) << e.m_name;
  }
}

// 6.11.3: byte, shortint, int, integer and longint default to signed; time, bit, reg and logic to
// unsigned; signed and unsigned override the default.
TEST_F(LogicVectorTest, IntegerTypesHaveTheirSignedness) {
  for (const char *const name : {"si", "i", "li", "by", "ig", "ss"}) {
    const hldb::Typespec *const ts = typespecOf(m_design, "integer_types", name);
    ASSERT_NE(ts, nullptr) << name;
    EXPECT_TRUE(hldb::getSigned(ts)) << name;
  }
  for (const char *const name : {"t", "bv", "lv", "rv", "ui"}) {
    const hldb::Typespec *const ts = typespecOf(m_design, "integer_types", name);
    ASSERT_NE(ts, nullptr) << name;
    EXPECT_FALSE(hldb::getSigned(ts)) << name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
