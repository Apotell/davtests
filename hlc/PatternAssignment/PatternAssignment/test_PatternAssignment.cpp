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

// Validates the HLDB model built for tests/PatternAssignment/dut.sv:
//
//   module dut();
//
//   typedef struct packed {
//     logic a;
//     logic b;
//   } typedef_struct;
//
//   typedef_struct c;
//   logic test = 1'b1;
//   assign c = '{
//     a : test == 1'b1 ? 1'b0 : 1'b1,
//     b : 1'b1 ? 1'b1 : 1'b0
//   };
//
//   typedef struct packed {
//     logic b;
//     typedef_struct inner;
//   } outer_struct;
//
//   outer_struct o;
//   assign o = '{b : 1'b0, inner : '{a : 1'b1, b : 1'b0}};
//
//   typedef_struct arr [2];
//   assign arr[1] = '{a : 1'b1, b : 1'b1};
//
//   endmodule
//
// The fixture assigns a structure assignment pattern with member keys
// (10.9.2) whose values are conditional operators (11.4.11), a pattern nested
// in another one, and a pattern to one element of an array. The .hlc also
// passes -synth.
//
// What is checked, and why:
//   - c is a variable of the packed structure typedef typedef_struct
//     (6.18, 7.2.1); test is a logic variable initialized to 1'b1 (6.8)
//   - there are three continuous assignments (10.3); the first targets c
//   - its RHS is an assignment pattern of 2 items; the keys a and b bind to
//     the structure members a and b (10.9.2)
//   - the keys of o's pattern bind to members of outer_struct; the pattern
//     given to member inner is nested, and its keys a and b bind to the
//     members of typedef_struct, inner's type (10.9: a nested pattern takes
//     the type of the member it gives a value to). Its b is not
//     outer_struct's b, though both are visible from the pattern
//   - arr[1]'s pattern has the type of an element of arr, typedef_struct, so
//     its keys bind to typedef_struct's members (7.4.5, 10.9.2)
//   - a's value is 'test == 1'b1 ? 1'b0 : 1'b1': a conditional operator
//     (11.4.11) whose condition is an equality (11.4.5) of the variable test
//     and 1'b1
//   - b's value is '1'b1 ? 1'b1 : 1'b0'
//   - dut's '()' declares one null port (37.14 detail 10)
//   - no fatal, syntax or error diagnostic: the file is legal
//
// Model convention: each 'member: value' item is a TaggedPattern whose tag
// is a RefObj bound to the TypespecMember and whose pattern is the value.
//
// What is NOT checked, and why:
//   - The value of c: reducing the pattern is elaboration, and no .hlc in
//     this suite elaborates.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/struct.h>
#include <hldb/tagged_pattern.h>
#include <hldb/typedef_typespec.h>
#include <hldb/typespec_member.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class PatternAssignmentTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PatternAssignment.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getDut() { return hldb::findByDefName<hldb::Module>("dut", m_design->getAllModules()); }

  static const hldb::Variable *getVar(std::string_view name) {
    return hldb::findByName<hldb::Variable>(name, getDut()->getVariables());
  }

  // The continuous assignment whose target is the variable 'name', or an element of it.
  static const hldb::ContAssign *getAssign(std::string_view name) {
    const hldb::Module *const m = getDut();
    const hldb::Variable *const v = getVar(name);
    if ((m == nullptr) || (v == nullptr) || (m->getContAssigns() == nullptr)) return nullptr;
    for (const hldb::ContAssign *const ca : *m->getContAssigns()) {
      if (hldb::getReferenced(ca->getLhs()) == v) return ca;
    }
    return nullptr;
  }

  static const hldb::Operation *getPattern(std::string_view name) {
    const hldb::ContAssign *const ca = getAssign(name);
    return (ca != nullptr) ? ca->getRhs<hldb::Operation>() : nullptr;
  }

  static const hldb::TaggedPattern *getItem(const hldb::Operation *pat, size_t i) {
    if ((pat == nullptr) || (pat->getOperands() == nullptr) || (i >= pat->getOperands()->size())) return nullptr;
    return any_cast<hldb::TaggedPattern>(pat->getOperands()->at(i));
  }

  // The structure of the variable 'name''s type, or of its element type for an array.
  static const hldb::Struct *getStruct(std::string_view name) {
    const hldb::Variable *const v = getVar(name);
    return (v != nullptr) ? hldb::getReferenced<hldb::Struct>(v->getTypespec()) : nullptr;
  }

  static void ExpectConstant(const hldb::Any *e, std::string_view text, std::string_view why) {
    const hldb::Constant *const c = any_cast<hldb::Constant>(e);
    ASSERT_NE(c, nullptr) << why << ": a literal";
    EXPECT_EQ(c->getDecompile(), text) << why;
  }

  // 'owner', when given, is the structure the key's member must belong to.
  static void ExpectKey(const hldb::TaggedPattern *tp, std::string_view member, const hldb::Struct *owner = nullptr,
                        std::string_view why = "") {
    ASSERT_NE(tp, nullptr) << "10.9.2: a member:value item";
    const hldb::RefObj *const key = tp->getTag<hldb::RefObj>();
    ASSERT_NE(key, nullptr);
    EXPECT_EQ(key->getName(), member);
    ASSERT_NE(key->getActual(), nullptr) << "key " << member << " is bound";
    const hldb::TypespecMember *const tm = key->getActual<hldb::TypespecMember>();
    ASSERT_NE(tm, nullptr) << "10.9.2: \"A member:value specifies an explicit value for a named member of the "
                              "structure.\"";
    EXPECT_EQ(tm->getName(), member);
    if (owner != nullptr) {
      EXPECT_EQ(tm, hldb::findByName<hldb::TypespecMember>(member, owner->getMembers())) << why;
    }
  }

  // Verifies 'e' is a conditional operator and returns its operands.
  static const hldb::Operation *checkConditional(const hldb::Any *e) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(e);
    EXPECT_NE(op, nullptr) << "11.4.11: a conditional operator";
    if ((op == nullptr) || (op->getOperands() == nullptr)) return nullptr;
    EXPECT_EQ(op->getOpType(), vpiConditionOp) << "11.4.11: '?:'";
    EXPECT_EQ(op->getOperands()->size(), 3u) << "condition, then and else";
    return (op->getOperands()->size() == 3) ? op : nullptr;
  }
};

TEST_F(PatternAssignmentTest, CIsTypedefStructAndTestIsLogic) {
  ASSERT_NE(getDut(), nullptr);
  const hldb::Variable *const c = getVar("c");
  ASSERT_NE(c, nullptr);
  ASSERT_NE(c->getTypespec(), nullptr);
  const hldb::TypedefTypespec *const td = c->getTypespec()->getActual<hldb::TypedefTypespec>();
  ASSERT_NE(td, nullptr) << "6.18: c is of the typedef type";
  EXPECT_EQ(td->getName(), "typedef_struct");
  const hldb::Variable *const t = getVar("test");
  ASSERT_NE(t, nullptr);
  ASSERT_NE(t->getTypespec(), nullptr);
  EXPECT_NE(t->getTypespec()->getActual<hldb::LogicTypespec>(), nullptr) << "6.11: logic";
  ExpectConstant(t->getExpr(), "1'b1", "6.8: test's initializer");
}

TEST_F(PatternAssignmentTest, ContAssignTargetsC) {
  const hldb::Module *const m = getDut();
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 3u) << "10.3: three continuous assignments";
  const hldb::ContAssign *const ca = getAssign("c");
  ASSERT_NE(ca, nullptr);
  const hldb::RefObj *const lhs = ca->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr) << "c is assigned as a whole";
  EXPECT_EQ(lhs->getActual(), getVar("c"));
}

TEST_F(PatternAssignmentTest, PatternKeysBindToMembersAAndB) {
  const hldb::Operation *const pat = getPattern("c");
  ASSERT_NE(pat, nullptr);
  EXPECT_EQ(pat->getOpType(), vpiAssignmentPatternOp) << "10.9.2: an assignment pattern";
  ASSERT_NE(pat->getOperands(), nullptr);
  ASSERT_EQ(pat->getOperands()->size(), 2u);
  ExpectKey(getItem(pat, 0), "a", getStruct("c"));
  ExpectKey(getItem(pat, 1), "b", getStruct("c"));
}

TEST_F(PatternAssignmentTest, NestedPatternKeysBindToMembersOfTheMemberType) {
  const hldb::Struct *const outer = getStruct("o");
  const hldb::Struct *const inner = getStruct("c");
  ASSERT_NE(outer, nullptr) << "o's type is outer_struct";
  ASSERT_NE(inner, nullptr) << "c's type is typedef_struct";
  ASSERT_NE(outer, inner);

  const hldb::Operation *const pat = getPattern("o");
  ASSERT_NE(pat, nullptr);
  EXPECT_EQ(pat->getOpType(), vpiAssignmentPatternOp) << "10.9.2: an assignment pattern";
  ASSERT_NE(pat->getOperands(), nullptr);
  ASSERT_EQ(pat->getOperands()->size(), 2u);
  ExpectKey(getItem(pat, 0), "b", outer, "10.9.2: o's key b names outer_struct's member b");
  ExpectKey(getItem(pat, 1), "inner", outer, "10.9.2: o's key inner names outer_struct's member inner");

  const hldb::TaggedPattern *const innerItem = getItem(pat, 1);
  ASSERT_NE(innerItem, nullptr);
  const hldb::Operation *const nested = any_cast<hldb::Operation>(innerItem->getPattern());
  ASSERT_NE(nested, nullptr) << "10.9: the value of inner is an assignment pattern";
  EXPECT_EQ(nested->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(nested->getOperands(), nullptr);
  ASSERT_EQ(nested->getOperands()->size(), 2u);
  ExpectKey(getItem(nested, 0), "a", inner, "10.9: the nested pattern has inner's type, typedef_struct");
  ExpectKey(getItem(nested, 1), "b", inner,
            "10.9: the nested key b names typedef_struct's b, not outer_struct's b");
}

TEST_F(PatternAssignmentTest, ElementPatternKeysBindToMembersOfTheElementType) {
  const hldb::Struct *const element = getStruct("c");
  ASSERT_NE(element, nullptr) << "c's type is typedef_struct";
  EXPECT_EQ(getStruct("arr"), element) << "7.4: arr is an array of typedef_struct";

  const hldb::ContAssign *const ca = getAssign("arr");
  ASSERT_NE(ca, nullptr) << "10.3: assign arr[1]";
  EXPECT_EQ(ca->getLhs<hldb::RefObj>(), nullptr) << "11.5.1: the target is one element of arr, not arr";

  const hldb::Operation *const pat = getPattern("arr");
  ASSERT_NE(pat, nullptr);
  EXPECT_EQ(pat->getOpType(), vpiAssignmentPatternOp) << "10.9.2: an assignment pattern";
  ASSERT_NE(pat->getOperands(), nullptr);
  ASSERT_EQ(pat->getOperands()->size(), 2u);
  ExpectKey(getItem(pat, 0), "a", element, "10.9.2: the pattern has the element type, typedef_struct");
  ExpectKey(getItem(pat, 1), "b", element, "10.9.2: the pattern has the element type, typedef_struct");
}

TEST_F(PatternAssignmentTest, ValueOfAIsConditionalOnTest) {
  const hldb::TaggedPattern *const tp = getItem(getPattern("c"), 0);
  ASSERT_NE(tp, nullptr);
  const hldb::Operation *const cond = checkConditional(tp->getPattern());
  ASSERT_NE(cond, nullptr);
  const hldb::Operation *const eq = any_cast<hldb::Operation>(cond->getOperands()->at(0));
  ASSERT_NE(eq, nullptr);
  EXPECT_EQ(eq->getOpType(), vpiEqOp) << "11.4.5: '=='";
  ASSERT_NE(eq->getOperands(), nullptr);
  ASSERT_EQ(eq->getOperands()->size(), 2u);
  const hldb::RefObj *const t = any_cast<hldb::RefObj>(eq->getOperands()->at(0));
  ASSERT_NE(t, nullptr);
  EXPECT_EQ(t->getActual(), getVar("test"));
  ExpectConstant(eq->getOperands()->at(1), "1'b1", "the compared literal");
  ExpectConstant(cond->getOperands()->at(1), "1'b0", "11.4.11: the then value");
  ExpectConstant(cond->getOperands()->at(2), "1'b1", "11.4.11: the else value");
}

TEST_F(PatternAssignmentTest, ValueOfBIsConstantConditional) {
  const hldb::TaggedPattern *const tp = getItem(getPattern("c"), 1);
  ASSERT_NE(tp, nullptr);
  const hldb::Operation *const cond = checkConditional(tp->getPattern());
  ASSERT_NE(cond, nullptr);
  ExpectConstant(cond->getOperands()->at(0), "1'b1", "11.4.11: the condition");
  ExpectConstant(cond->getOperands()->at(1), "1'b1", "11.4.11: the then value");
  ExpectConstant(cond->getOperands()->at(2), "1'b0", "11.4.11: the else value");
}

TEST_F(PatternAssignmentTest, DutHasOneNullPort) {
  const hldb::Module *const m = getDut();
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getPorts(), nullptr) << "37.14 detail 10: '()' declares a null port";
  ASSERT_EQ(m->getPorts()->size(), 1u);
  EXPECT_EQ(m->getPorts()->at(0)->getName(), "");
}

TEST_F(PatternAssignmentTest, NoFatalSyntaxOrErrorDiagnostics) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0) << "the file is legal SystemVerilog";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
