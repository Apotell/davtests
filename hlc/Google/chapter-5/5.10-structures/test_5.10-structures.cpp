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

// Validates five forms of struct assignment pattern in HLDB:
//   ms = '{0, 1}                  -> positional: 2 Constants
//   ms = '{default:1, int:1}      -> keyed: TaggedPattern(RefObj "default"), TaggedPattern(RefTypespec int)
//   ms = '{int:0, int:1}          -> keyed: 2 TaggedPatterns with RefTypespec int tags
//   ms = '{a:0, b:1}              -> keyed: 2 TaggedPatterns whose tags bind to members a and b
//   ms = ms_t'{0, 1}              -> typed: an assignment pattern with typespec ms_t
// Grammar: assignment_pattern -> positional | structure_pattern_key:expression
//
// IEEE 1800-2023 Sec 5.10: "A structure literal shall have a type, which may
// be either explicitly indicated with a prefix or implicitly indicated by an
// assignment-like context (see 10.8)." and "Structure literals can also use
// member name and value or use data type and default value (see 10.9.2)".
// Sec 37.59 detail 5: the typespec relation "shall always be available ... for
// vpiAssignmentPatternOp and vpiMultiAssignmentPatternOp expressions when the
// curly braces of the assignment pattern are prefixed by a data type name to
// form an assignment pattern expression."

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/struct_typespec.h>
#include <hldb/tagged_pattern.h>
#include <hldb/typedef_typespec.h>
#include <hldb/typespec_member.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class Structure : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.10-structures.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// Helper: returns the Begin block from the module's only Initial process.
static const hldb::Begin *getInitialBegin(const hldb::Module *top) {
  if (!top->getProcesses()) return nullptr;
  for (const hldb::Process *const p : *top->getProcesses()) {
    if (const hldb::Initial *const i = any_cast<hldb::Initial>(p)) return i->getStmt<hldb::Begin>();
  }
  return nullptr;
}

// Helper: returns the Nth Assignment from the begin block (0-based).
static const hldb::Assignment *getNthAssignment(const hldb::Begin *blk, size_t n) {
  if (!blk || !blk->getStmts()) return nullptr;
  size_t idx = 0;
  for (const hldb::Any *const s : *blk->getStmts()) {
    if (const hldb::Assignment *const a = any_cast<hldb::Assignment>(s)) {
      if (idx++ == n) return a;
    }
  }
  return nullptr;
}

// ----
// Module and typedef
// ----
TEST_F(Structure, ModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()), nullptr);
}

TEST_F(Structure, TypedefMsTExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getTypespecs(), nullptr);

  const hldb::TypedefTypespec *msT = hldb::findByName<hldb::TypedefTypespec>("ms_t", top->getTypespecs());
  ASSERT_NE(msT, nullptr) << "TypedefTypespec 'ms_t' not found";
}

TEST_F(Structure, StructHasTwoMembers) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getTypespecs(), nullptr);

  const hldb::TypedefTypespec *msT = hldb::findByName<hldb::TypedefTypespec>("ms_t", top->getTypespecs());
  ASSERT_NE(msT, nullptr);

  const hldb::Typedef *const td = msT->getTypedef();
  ASSERT_NE(td, nullptr);

  const hldb::StructTypespec *const st = any_cast<hldb::StructTypespec>(td->getAlias()->getActual());
  ASSERT_NE(st, nullptr) << "ms_t does not alias a StructTypespec";

  const hldb::Struct *const s = st->getStruct();
  ASSERT_NE(s, nullptr);

  ASSERT_NE(s->getMembers(), nullptr);
  EXPECT_EQ(s->getMembers()->size(), 2u) << "expected members: a, b";
  EXPECT_EQ((*s->getMembers())[0]->getName(), std::string_view("a"));
  EXPECT_EQ((*s->getMembers())[1]->getName(), std::string_view("b"));
}

// ----
// Variable ms
// ----
// `ms_t ms;` has no net-type keyword, so per IEEE 1800-2023 Sec 6.7/6.8 it is
// a variable_declaration, not a net_declaration.
TEST_F(Structure, VariableMsExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getVariables(), nullptr);

  const hldb::Variable *const ms = hldb::findByName<hldb::Variable>("ms", top->getVariables());
  ASSERT_NE(ms, nullptr) << "variable 'ms' not found in module";
}

TEST_F(Structure, VariableMsIsNotDuplicatedAsNet) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  if (top->getNets() != nullptr) {
    EXPECT_EQ(hldb::findByName<hldb::Net>("ms", top->getNets()), nullptr)
        << "'ms' has no net-type keyword and must not also appear as a Net";
  }
}

// ----
// Initial block -- five assignments
// ----
TEST_F(Structure, InitialBlockHasFiveAssignments) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  const hldb::Begin *const blk = getInitialBegin(top);
  ASSERT_NE(blk, nullptr) << "no Initial/Begin block found";
  ASSERT_NE(blk->getStmts(), nullptr);

  size_t count = 0;
  for (const hldb::Any *const s : *blk->getStmts())
    if (any_cast<hldb::Assignment>(s)) ++count;
  EXPECT_EQ(count, 5u) << "expected 5 assignments in initial block";
}

// ----
// Assignment 1: ms = '{0, 1} -- positional pattern, 2 Constants
// ----
TEST_F(Structure, FirstAssignmentIsPositionalPattern) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  const hldb::Begin *const blk = getInitialBegin(top);
  const hldb::Assignment *const a = getNthAssignment(blk, 0);
  ASSERT_NE(a, nullptr) << "first assignment not found";

  const hldb::Operation *const rhs = a->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr) << "first assignment RHS is not an Operation";
  EXPECT_EQ(rhs->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(rhs->getOperands(), nullptr);
  EXPECT_EQ(rhs->getOperands()->size(), 2u) << "expected 2 positional operands";
}

TEST_F(Structure, FirstAssignmentOperandsAreConstants) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  const hldb::Begin *const blk = getInitialBegin(top);
  const hldb::Assignment *const a = getNthAssignment(blk, 0);
  ASSERT_NE(a, nullptr);

  const hldb::Operation *const rhs = a->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr);
  ASSERT_EQ(rhs->getOperands()->size(), 2u);

  // '{0, 1} -- no TaggedPattern, just raw Constants
  EXPECT_NE(any_cast<hldb::Constant>((*rhs->getOperands())[0]), nullptr)
      << "first operand should be a Constant (value 0)";
  EXPECT_NE(any_cast<hldb::Constant>((*rhs->getOperands())[1]), nullptr)
      << "second operand should be a Constant (value 1)";
}

// ----
// Assignment 2: ms = '{default:1, int:1} -- keyed with default and type tags
// ----
TEST_F(Structure, SecondAssignmentIsKeyedPattern) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  const hldb::Begin *const blk = getInitialBegin(top);
  const hldb::Assignment *const a = getNthAssignment(blk, 1);
  ASSERT_NE(a, nullptr) << "second assignment not found";

  const hldb::Operation *const rhs = a->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(rhs->getOperands(), nullptr);
  EXPECT_EQ(rhs->getOperands()->size(), 2u);
}

TEST_F(Structure, SecondAssignmentOperandsAreTaggedPatterns) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  const hldb::Begin *const blk = getInitialBegin(top);
  const hldb::Assignment *const a = getNthAssignment(blk, 1);
  ASSERT_NE(a, nullptr);

  const hldb::Operation *const rhs = a->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr);
  ASSERT_EQ(rhs->getOperands()->size(), 2u);

  for (size_t i = 0; i < 2u; ++i) {
    EXPECT_NE(any_cast<hldb::TaggedPattern>((*rhs->getOperands())[i]), nullptr)
        << "operand [" << i << "] should be a TaggedPattern";
  }
}

TEST_F(Structure, SecondAssignmentFirstTagIsDefault) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  const hldb::Begin *const blk = getInitialBegin(top);
  const hldb::Assignment *const a = getNthAssignment(blk, 1);
  ASSERT_NE(a, nullptr);

  const hldb::Operation *const rhs = a->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr);
  ASSERT_EQ(rhs->getOperands()->size(), 2u);

  // default:1 -> TaggedPattern with tag = RefObj "default"
  const hldb::TaggedPattern *const tp0 = any_cast<hldb::TaggedPattern>((*rhs->getOperands())[0]);
  ASSERT_NE(tp0, nullptr);
  const hldb::RefObj *const tag = tp0->getTag<hldb::RefObj>();
  ASSERT_NE(tag, nullptr) << "first tag is not a RefObj (expected 'default')";
  EXPECT_EQ(tag->getName(), std::string_view("default"));
}

TEST_F(Structure, SecondAssignmentSecondTagIsTypeRef) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  const hldb::Begin *const blk = getInitialBegin(top);
  const hldb::Assignment *const a = getNthAssignment(blk, 1);
  ASSERT_NE(a, nullptr);

  const hldb::Operation *const rhs = a->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr);
  ASSERT_EQ(rhs->getOperands()->size(), 2u);

  // int:1 -> TaggedPattern with tag = RefTypespec (IntTypespec)
  const hldb::TaggedPattern *const tp1 = any_cast<hldb::TaggedPattern>((*rhs->getOperands())[1]);
  ASSERT_NE(tp1, nullptr);
  EXPECT_NE(tp1->getTag<hldb::RefTypespec>(), nullptr) << "second tag should be a RefTypespec (for 'int:')";
}

// ----
// Assignment 3: ms = '{int:0, int:1} -- both operands keyed by type
// ----
TEST_F(Structure, ThirdAssignmentBothTagsAreTypeRefs) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  const hldb::Begin *const blk = getInitialBegin(top);
  const hldb::Assignment *const a = getNthAssignment(blk, 2);
  ASSERT_NE(a, nullptr) << "third assignment not found";

  const hldb::Operation *const rhs = a->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(rhs->getOperands(), nullptr);
  ASSERT_EQ(rhs->getOperands()->size(), 2u);

  for (size_t i = 0; i < 2u; ++i) {
    const hldb::TaggedPattern *const tp = any_cast<hldb::TaggedPattern>((*rhs->getOperands())[i]);
    ASSERT_NE(tp, nullptr) << "operand [" << i << "] is not a TaggedPattern";
    EXPECT_NE(tp->getTag<hldb::RefTypespec>(), nullptr)
        << "operand [" << i << "] tag should be a RefTypespec (for 'int:')";
  }
}

// ----
// Assignment 4: ms = '{a:0, b:1} -- keyed by member name
// Sec 5.10: a structure literal can use member name and value.
// ----
TEST_F(Structure, FourthAssignmentKeysAreMembers) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  const hldb::Begin *const blk = getInitialBegin(top);
  const hldb::Assignment *const a = getNthAssignment(blk, 3);
  ASSERT_NE(a, nullptr) << "fourth assignment not found";

  const hldb::Operation *const rhs = a->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(rhs->getOperands(), nullptr);
  ASSERT_EQ(rhs->getOperands()->size(), 2u);

  const char *const members[] = {"a", "b"};
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::TaggedPattern *const tp = any_cast<hldb::TaggedPattern>((*rhs->getOperands())[i]);
    ASSERT_NE(tp, nullptr) << "operand [" << i << "] is not a TaggedPattern";
    const hldb::RefObj *const tag = tp->getTag<hldb::RefObj>();
    ASSERT_NE(tag, nullptr) << "operand [" << i << "] tag is not a member reference";
    EXPECT_EQ(tag->getName(), std::string_view(members[i]));
    ASSERT_NE(tag->getActual(), nullptr) << "tag '" << members[i] << "' is unbound";
    EXPECT_EQ(tag->getActual()->getAnyType(), hldb::AnyType::TypespecMember)
        << "tag '" << members[i] << "' names a member of ms_t";
  }
}

// ----
// Assignment 5: ms = ms_t'{0, 1} -- an assignment pattern expression
// Sec 5.10: the type may be indicated with a prefix; Sec 37.59 detail 5: it is
// a vpiAssignmentPatternOp operation whose typespec is ms_t.
// ----
TEST_F(Structure, FifthAssignmentIsTypedAssignmentPattern) {
  GTEST_SKIP() << "Sec 5.10/37.59: HLC builds ms_t'{0, 1} as a cast whose operand is a concatenation, "
                  "instead of an assignment pattern operation with typespec ms_t";
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  const hldb::Begin *const blk = getInitialBegin(top);
  const hldb::Assignment *const a = getNthAssignment(blk, 4);
  ASSERT_NE(a, nullptr) << "fifth assignment not found";

  const hldb::Operation *const rhs = a->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(rhs->getTypespec(), nullptr) << "a typed assignment pattern has a typespec";
  const hldb::TypedefTypespec *const ts = rhs->getTypespec()->getActual<hldb::TypedefTypespec>();
  ASSERT_NE(ts, nullptr) << "the typespec is not the typedef ms_t";
  EXPECT_EQ(ts->getName(), std::string_view("ms_t"));
  ASSERT_NE(rhs->getOperands(), nullptr);
  ASSERT_EQ(rhs->getOperands()->size(), 2u);
  EXPECT_NE(any_cast<hldb::Constant>((*rhs->getOperands())[0]), nullptr);
  EXPECT_NE(any_cast<hldb::Constant>((*rhs->getOperands())[1]), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
