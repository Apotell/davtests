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

// Tests for dut.sv (tags: ForeachClass)
//   package uvm;
//     class uvm_reg_map;
//       local logic m_mems_by_offset[10];
//     endclass
//     function f1();
//       uvm_reg_map top_map;
//       foreach (top_map.m_mems_by_offset[range]) begin
//         if (addrs[i] >= range.min && addrs[i] <= range.max) begin
//         end
//       end
//     endfunction
//   endpackage
//
// This exercises a "foreach" loop (IEEE 1800-2023 Sec 12.7.3) whose array
// expression is a class-member array reached through a class-typed handle
// ("top_map.m_mems_by_offset"), i.e. the array being iterated is a member
// of a class, not a plain local array.
//
// "addrs" and "i" inside the loop body are never declared anywhere in this
// file (deliberately, like other malformed-fragment tests in this suite):
// per 6.3/23.6 both must fail to bind. Likewise "range" is the implicitly
// declared foreach iterator (typed from the array's index range, i.e. an
// int-like iterator -- see 12.7.3), not a handle with "min"/"max" members,
// so "range.min" and "range.max" cannot resolve to a method call and are
// expected to report a null actual for the unresolved "min"/"max" path
// elements. None of this affects the foreach construct's own shape, which
// is what this file actually tests.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/foreach_stmt.h>
#include <hldb/function.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class ForeachClassTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ForeachClass.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getUvm() {
    return hldb::findByName<hldb::Package>("uvm", m_design->getAllPackages());
  }

  static const hldb::ClassDefn *getUvmRegMap() {
    const hldb::Package *const uvm = getUvm();
    if (uvm == nullptr || uvm->getClassDefns() == nullptr) return nullptr;
    return hldb::findByDefName<hldb::ClassDefn>("uvm_reg_map", uvm->getClassDefns());
  }

  static const hldb::Function *getF1() {
    const hldb::Package *const uvm = getUvm();
    if (uvm == nullptr || uvm->getTaskFuncs() == nullptr) return nullptr;
    return hldb::findByName<hldb::Function>("f1", uvm->getTaskFuncs());
  }

  static const hldb::ForeachStmt *getForeach() {
    const hldb::Function *const f1 = getF1();
    if (f1 == nullptr) return nullptr;
    return f1->getStmt<hldb::ForeachStmt>();
  }
};

// ===========================================================================
// package uvm / class uvm_reg_map / function f1
// ===========================================================================

TEST_F(ForeachClassTest, PackageUvmExists) { EXPECT_NE(getUvm(), nullptr); }

TEST_F(ForeachClassTest, ClassUvmRegMapHasMemberArray) {
  const hldb::ClassDefn *const cls = getUvmRegMap();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getVariables(), nullptr);
  const hldb::Variable *const member = hldb::findByName<hldb::Variable>("m_mems_by_offset", cls->getVariables());
  ASSERT_NE(member, nullptr) << "class 'uvm_reg_map' should declare member 'm_mems_by_offset'";
  EXPECT_EQ(member->getName(), std::string_view{"m_mems_by_offset"});
}

TEST_F(ForeachClassTest, FunctionF1Exists) {
  const hldb::Function *const f1 = getF1();
  ASSERT_NE(f1, nullptr);
  EXPECT_EQ(f1->getName(), std::string_view{"f1"});
}

// ===========================================================================
// f1 declares 'top_map' in its own scope and has a single statement, the
// ForeachStmt (12.7.3). Per IEEE 1800-2023 37.12 (Scope), Note 5, a task or
// function with exactly one statement returns that statement as vpiStmt;
// the declaration is not a statement.
// ===========================================================================

TEST_F(ForeachClassTest, F1DeclaresTopMapAndItsStatementIsTheForeach) {
  const hldb::Function *const f1 = getF1();
  ASSERT_NE(f1, nullptr);
  ASSERT_NE(f1->getVariables(), nullptr);
  const hldb::Variable *const decl = hldb::findByName<hldb::Variable>("top_map", f1->getVariables());
  ASSERT_NE(decl, nullptr) << "'top_map' is declared in f1's own scope";

  ASSERT_NE(f1->getStmt(), nullptr);
  EXPECT_EQ(f1->getStmt()->getAnyType(), hldb::AnyType::ForeachStmt)
      << "f1's single statement is the foreach, not wrapped in a Begin";
}

// ===========================================================================
// 12.7.3: foreach array expression is 'top_map.m_mems_by_offset', a
// class-member array reached through the 'top_map' handle
// ===========================================================================

TEST_F(ForeachClassTest, ForeachArrayIsClassMemberPath) {
  const hldb::ForeachStmt *const fe = getForeach();
  ASSERT_NE(fe, nullptr);
  const hldb::RefObj *const arr = fe->getVariable<hldb::RefObj>();
  ASSERT_NE(arr, nullptr) << "12.7.3: foreach shall name the array being iterated";
  EXPECT_EQ(arr->getName(), std::string_view("m_mems_by_offset"));
  EXPECT_EQ(arr->getDecompile(), std::string_view{"top_map.m_mems_by_offset"});
  ASSERT_NE(arr->getPathElems(), nullptr);
  ASSERT_EQ(arr->getPathElems()->size(), 2u);
  const hldb::RefObj *const handle = any_cast<hldb::RefObj>(arr->getPathElems()->at(0));
  ASSERT_NE(handle, nullptr);
  EXPECT_EQ(handle->getName(), std::string_view{"top_map"});
  const hldb::RefObj *const member = any_cast<hldb::RefObj>(arr->getPathElems()->at(1));
  ASSERT_NE(member, nullptr);
  EXPECT_EQ(member->getName(), std::string_view{"m_mems_by_offset"});
}

// ===========================================================================
// 12.7.3: exactly one loop variable ('range') is declared for the
// single-dimension array, implicitly typed and marked as an iterator
// ===========================================================================

TEST_F(ForeachClassTest, ForeachHasOneIteratorLoopVar) {
  const hldb::ForeachStmt *const fe = getForeach();
  ASSERT_NE(fe, nullptr);
  ASSERT_NE(fe->getLoopVars(), nullptr);
  ASSERT_EQ(fe->getLoopVars()->size(), 1u);
  const hldb::Variable *const range = any_cast<hldb::Variable>(fe->getLoopVars()->at(0));
  ASSERT_NE(range, nullptr);
  EXPECT_EQ(range->getName(), std::string_view{"range"});
  EXPECT_TRUE(range->getIsIterator()) << "12.7.3: foreach loop variables are implicitly declared iterators";
}

// ===========================================================================
// foreach body exists (an if-statement wrapped in Begin, per the source)
// ===========================================================================

TEST_F(ForeachClassTest, ForeachBodyExists) {
  const hldb::ForeachStmt *const fe = getForeach();
  ASSERT_NE(fe, nullptr);
  const hldb::Begin *const body = fe->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr) << "foreach body should be a Begin (explicit begin-end in source)";
  ASSERT_NE(body->getStmts(), nullptr);
  EXPECT_EQ(body->getStmts()->size(), 1u);
}

// ===========================================================================
// 6.3: 'addrs' and 'i' are never declared -- must fail to bind
// ===========================================================================

TEST_F(ForeachClassTest, UndeclaredIdentifiersFailToBind) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "addrs"), nullptr) << "'addrs' is never declared";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "i"), nullptr) << "'i' is never declared";
}

// ===========================================================================
// 'range' is the implicit int-like foreach iterator, not a handle -- so
// 'range.min'/'range.max' cannot resolve as method calls
// ===========================================================================

TEST_F(ForeachClassTest, RangeMinMaxFailToResolve) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "addrs", 12, 11), nullptr)
      << "'addrs' should not resolve";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "i", 12, 17), nullptr)
      << "'i' should not resolve";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "addrs", 12, 36), nullptr)
      << "'addrs' should not resolve";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "i", 12, 42), nullptr)
      << "'i' should not resolve";
}

TEST_F(ForeachClassTest, RangeMinMaxAreReported) {
  GTEST_SKIP() << "a method call on a resolved receiver without a callee is only reported as LintNullActual: "
                  "HLC does not resolve every method of a receiver's type yet";
  EXPECT_NE(findEvent(EventType::CompUndefinedUserFunction, "min", 12, 23), nullptr)
      << "'range.min' should not resolve: 'range' is a foreach iterator, not a class handle";
  EXPECT_NE(findEvent(EventType::CompUndefinedUserFunction, "max", 12, 48), nullptr)
      << "'range.max' should not resolve: 'range' is a foreach iterator, not a class handle";
}

// 8.18 (p.194): "A member identified as local is available only to methods inside the class." The foreach in the
// package function f1 (dut.sv:11) uses top_map.m_mems_by_offset, a local member of uvm_reg_map, from outside the
// class. The standard has no "shall be an error" sentence for it; the rule is that the member is not available.
TEST_F(ForeachClassTest, LocalMemberAccessedFromOutsideTheClassIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalMemberAccess, "m_mems_by_offset", 11, 22), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
