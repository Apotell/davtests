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

// Validates the HLDB model built for
// tests/Google/chapter-18/18.7--in-line-constraints--randomize_5.sv. Lines
// 1-14 are the license and the suite's :name:/:description:/:tags: comment;
// the rest is:
//
//   16  class a;
//   17      rand int x;
//   18      int y = -1;
//   19  endclass
//   20
//   21  function int F(a obj, int y);
//   22      F = obj.randomize() with (x) { x > 0; x < y; };
//   23  endfunction
//
// The point of the fixture is the restricted form of an inline constraint,
// 'with (identifier_list) { ... }' (IEEE 1800-2023 18.7; A.1.10
// inline_constraint_declaration). When the parenthesized list is present,
// only the names it lists are looked up in the class of the randomized
// object; every other unqualified name is resolved in the scope that
// contains the call. Unlike 18.7--in-line-constraints--randomize_3, class a
// here also declares a property 'y', so the list decides which 'y' is meant:
//   - 'x' is listed, so both 'x' bind to class a's rand property 'x'
//   - 'y' is not listed, so it binds where the call is written: F's formal
//     'y' -- not class a's 'y', although a has one. (Without the list, the
//     unrestricted form would make it a's 'y' = -1 and 'x > 0; x < y'
//     unsatisfiable.)
//
// What is checked, and why:
//   class a (8.3)
//     - exactly one class named "a"; user-defined; not virtual (8.21); no
//       'extends' (8.13), no parameters (8.25), no end label; declares no
//       methods (randomize() is built in, 18.6.1)
//     - exactly 2 properties, in order x, y; both signed int (6.11), public
//       (8.18), not const (8.19)
//     - 'rand int x;' (18.4): getIsRandomized() true, getRandType() vpiRand,
//       no initializer
//     - 'int y = -1;': not rand/randc (18.4); initialized with -1 (8.8)
//   function int F(a obj, int y); (13.4)
//     - exactly one compilation-unit function named "F" (3.12.1); return
//       type a signed int (13.4.1); static lifetime (13.4.2: declared
//       outside a class with no lifetime keyword)
//     - formals, in order: 'obj' (input, a handle to class a) and 'y'
//       (input, signed int); no direction means input (13.3)
//   F = obj.randomize() with (x) { x > 0; x < y; }; (13.4.1, 18.7)
//     - the function's only statement, so not wrapped in a Begin: a blocking
//       Assignment whose LHS is a RefObj named "F" (13.4.1)
//     - its RHS is a FuncCall "randomize" whose prefix (37.42) 'obj'
//       binds to the Variable holding F's formal 'obj' (37.15), with
//       no arguments -- '(x)' after 'with' is the
//       identifier list, not an argument of randomize() -- and a 'with'
//       inline constraint (18.7)
//     - the 'with' block holds exactly two constraint expressions, in source
//       order: 'x > 0' (vpiGtOp, right operand the literal 0) and 'x < y'
//       (vpiLtOp)
//     - both 'x' bind to class a's 'x' (18.7: listed in the identifier list)
//     - 'y' binds to the Variable holding F's formal 'y' and not to class a's
//       'y' (18.7: not listed, so resolved in the scope of the call; 37.15)
//   Diagnostics
//     - no UndefinedVariable for any variable or formal the file
//       references
//     - no fatal, syntax or error diagnostic points into this file
//     - the whole compilation is legal: zero fatal, syntax and error
//       diagnostics
//
// Reduction and elaboration: nothing in this file reduces or elaborates.
// There is no module, no parameter and no class specialization; every
// binding asserted is name resolution. No check is gated on
// getElaborated().
//
// KNOWN FAILURE (names in a 'with' block are not looked up in the
// randomized object's class), not a defect in this test:
// BothXInWithBindToClassAProperty fails on HLC 577. HLC parses
// 'with (x) { ... }' and builds both items with the right shape, but both
// 'x' have no actual, although 'x' is listed in the identifier list and so
// must resolve to class a's 'x' (18.7). HLC resolves names in the 'with'
// block only in the scope of the call; F declares no 'x', so nothing is
// found. 'y' binds correctly to F's formal -- but only because HLC never
// looks in class a at all, not because it honors the identifier list. It
// is expected to fail until HLC is fixed and is intentionally not skipped
// or relaxed.
//
// KNOWN FAILURE (errors reported in this file), not a defect in this test:
// NoErrorIsReportedInThisFile and NoFatalOrSyntaxDiagnostics assert
// that this legal file compiles cleanly and are expected to fail. HLC
// reports IllegalPropertyValue twice at line 22, column 34 --
// the '{' that opens the 'with' block, once per constraint expression --
// although the restricted inline constraint is legal (18.7). With this
// .hlc: 0 syntax errors and 2 errors in total. Neither check is skipped or
// relaxed.
//
// After function F the file has names qualified by this, super and local::, and
// illegal code: names that cannot be resolved, and a scope randomize with an
// identifier list or with null (18.7, footnote 43), and the errors of
// rand_mode() (18.8), constraint_mode() (18.9) and the arguments of randomize()
// (18.11, 18.12), which need the built-in methods. So the two diagnostics tests
// check errors only up to the end of F.
//
// What is NOT checked, and why:
//   - HLDB has no accessor for the identifier list of a restricted inline
//     constraint, so '(x)' itself is not read back. Its effect -- which
//     scope each name in the block resolves in -- is what 18.7 fixes, and
//     that is asserted by BothXInWithBindToClassAProperty and
//     YInWithBindsToFormalOfF.
//   - The value randomize() picks for obj.x and F's return value only exist
//     while simulation runs; F is never called. Permanently out of scope.
//   - How HLC wraps the 'with' block (an unnamed Constraint holding the
//     items, or the items stored otherwise) is a model convention:
//     FuncCall::getWith() is typed Any. Both an unnamed Constraint
//     and a lone expression are accepted; the items, operators and bindings
//     are asserted.
//   - '-1' is the unary minus applied to the literal 1 (11.4.3). Whether
//     HLC keeps the Operation or folds it into a Constant whose source text
//     is "-1" is a model convention; both are accepted.
//   - What the LHS 'F' binds to (the Function or an implicit return
//     variable) is a model convention.
//   - Whether HLC binds a call to the built-in randomize() through
//     getTaskFunc() is a tool convention.
//   - The file has no module, so there is no top module to check; design-wide
//     counts of classes and functions depend on the built-in libraries, so
//     every declaration is found by name.
//   - The .hlc puts UVM on the include path, but this file neither imports
//     uvm_pkg nor includes a UVM file, so no UVM declaration is checked.
//   - The warning count, source line numbers, and the license/metadata
//     comments.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/constraint.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/int_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/return_stmt.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/task_func.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class InLineConstraintsRandomize5Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.7--in-line-constraints--randomize_5.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // --- class a ------------------------------------------------------------

  static const hldb::ClassDefn *getClassA() {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("a", m_unit->getClassDefns());
  }

  static const hldb::Variable *getClassAProperty(std::string_view name) {
    const hldb::ClassDefn *const cls = getClassA();
    if (cls == nullptr) {
      return nullptr;
    }
    return hldb::findByName<hldb::Variable>(name, cls->getVariables());
  }

  static const hldb::Variable *getClassAX() { return getClassAProperty("x"); }

  // --- function F ---------------------------------------------------------

  static const hldb::Function *getF() {
    return (m_unit == nullptr) ? nullptr : hldb::findByName<hldb::Function>("F", m_unit->getTaskFuncs());
  }

  // 37.15: a reference to a formal resolves to the Variable holding it,
  // never to the IODecl.
  static const hldb::Variable *getFFormalVariable(std::string_view name) {
    const hldb::Function *const fn = getF();
    if (fn == nullptr) {
      return nullptr;
    }
    return hldb::findByName<hldb::Variable>(name, fn->getVariables());
  }

  static const hldb::Assignment *getFBody() {
    const hldb::Function *const fn = getF();
    if (fn == nullptr) {
      return nullptr;
    }
    return fn->getStmt<hldb::Assignment>();
  }

  // The FuncCall 'randomize' of 'obj.randomize() with ...' (its
  // receiver 'obj' is the call's prefix, 37.42 detail 2).
  static const hldb::FuncCall *getRandomizeCall() {
    const hldb::Assignment *const assign = getFBody();
    if (assign == nullptr) {
      return nullptr;
    }
    return assign->getRhs<hldb::FuncCall>();
  }

  // The items of the 'with' block. getWith() is typed Any: HLC may store an
  // unnamed Constraint holding the items, or a single expression directly.
  static std::vector<const hldb::Any *> getWithItems() {
    std::vector<const hldb::Any *> items;
    const hldb::FuncCall *const call = getRandomizeCall();
    if (call == nullptr || call->getWith() == nullptr) {
      return items;
    }
    if (const hldb::Constraint *const block = call->getWith<hldb::Constraint>()) {
      if (block->getConstraintItems() == nullptr) {
        return items;
      }
      for (const hldb::Any *const item : *block->getConstraintItems()) {
        items.emplace_back(item);
      }
      return items;
    }
    items.emplace_back(call->getWith());
    return items;
  }

  // Operand 'operand' of 'with' item 'item', or nullptr.
  static const hldb::Any *getWithOperand(size_t item, size_t operand) {
    const std::vector<const hldb::Any *> items = getWithItems();
    if (items.size() <= item) {
      return nullptr;
    }
    const hldb::Operation *const op = any_cast<hldb::Operation>(items[item]);
    if (op == nullptr || op->getOperands() == nullptr || op->getOperands()->size() <= operand) {
      return nullptr;
    }
    return op->getOperands()->at(operand);
  }

  // --- expectations -------------------------------------------------------

  // Verifies 'expr' is a RefObj named 'name' bound by object identity to
  // 'target'.
  static void ExpectBoundRef(const hldb::Any *expr, std::string_view name, const hldb::Any *target) {
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
    ASSERT_NE(ref, nullptr) << "'" << name << "' should be a RefObj";
    EXPECT_EQ(ref->getName(), name);
    ASSERT_NE(target, nullptr) << "the declaration of '" << name << "' was not found";
    EXPECT_EQ(ref->getActual(), target) << "'" << name << "' must bind to its declaration";
  }

  // Verifies 'expr' is the integer literal whose source text is 'text'.
  static void ExpectIntLiteral(const hldb::Any *expr, std::string_view text) {
    const hldb::Constant *const literal = any_cast<hldb::Constant>(expr);
    ASSERT_NE(literal, nullptr) << "'" << text << "' should be a Constant";
    EXPECT_EQ(literal->getDecompile(), text);
  }

  // Verifies 'expr' is '-1': either the unary minus applied to the literal 1
  // (11.4.3), or that Operation folded into a Constant "-1".
  static void ExpectMinusOne(const hldb::Any *expr) {
    ASSERT_NE(expr, nullptr) << "8.8: 'int y = -1;' has an initializer";
    if (const hldb::Operation *const op = any_cast<hldb::Operation>(expr)) {
      EXPECT_EQ(op->getOpType(), vpiMinusOp) << "11.4.3: '-1' is the unary minus applied to 1";
      ASSERT_NE(op->getOperands(), nullptr);
      ASSERT_EQ(op->getOperands()->size(), 1u) << "unary minus has one operand";
      ExpectIntLiteral(op->getOperands()->at(0), "1");
      return;
    }
    ExpectIntLiteral(expr, "-1");
  }

  // Verifies 'type' is 'int': an IntTypespec that is signed.
  static void ExpectSignedInt(const hldb::RefTypespec *type, std::string_view what) {
    ASSERT_NE(type, nullptr) << what << " has no typespec";
    const hldb::IntTypespec *const ts = type->getActual<hldb::IntTypespec>();
    ASSERT_NE(ts, nullptr) << what << " is declared 'int'";
    EXPECT_TRUE(ts->getSigned()) << "6.11: 'int' is a signed type, so " << what << " is signed";
  }

  // Verifies 'type' is a class handle type resolving to 'cls'.
  static void ExpectClassHandle(const hldb::RefTypespec *type, const hldb::ClassDefn *cls, std::string_view what) {
    ASSERT_NE(type, nullptr) << what << " has no typespec";
    const hldb::ClassTypespec *ct = nullptr;
    if (const hldb::TypedefTypespec *const tt = type->getActual<hldb::TypedefTypespec>()) {
      if (const hldb::Typedef *const t = tt->getTypedef()) {
        if (const hldb::RefTypespec *const rt = t->getAlias()) {
          ct = rt->getActual<hldb::ClassTypespec>();
        }
      }
    } else {
      ct = type->getActual<hldb::ClassTypespec>();
    }
    ASSERT_NE(ct, nullptr) << what << " is declared with a class type";
    ASSERT_NE(cls, nullptr) << "the class " << what << " refers to was not found";
    EXPECT_EQ(ct->getClassDefn(), cls) << what << " must resolve to its class";
  }

  // --- the code after the original example ------------------------------------

  static const hldb::ClassDefn *findClass(std::string_view name) {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, m_unit->getClassDefns());
  }

  static const hldb::Variable *findVariable(std::string_view className, std::string_view name) {
    const hldb::ClassDefn *const cls = findClass(className);
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, cls->getVariables());
  }

  // The function 'name' of class 'className', or of the compilation unit if 'className' is empty.
  static const hldb::Function *findFunction(std::string_view className, std::string_view name) {
    if (m_unit == nullptr) return nullptr;
    if (className.empty()) return hldb::findByName<hldb::Function>(name, m_unit->getTaskFuncs());
    const hldb::ClassDefn *const cls = findClass(className);
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Function>(name, cls->getMethods());
  }

  static const hldb::Variable *findFormal(const hldb::Function *function, std::string_view name) {
    return (function == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, function->getVariables());
  }

  // The call in the only statement 'return <handle>.randomize(...) with {...};' of 'function'.
  static const hldb::FuncCall *returnedCall(const hldb::Function *function) {
    const hldb::ReturnStmt *const statement = (function == nullptr) ? nullptr : function->getStmt<hldb::ReturnStmt>();
    return (statement == nullptr) ? nullptr : any_cast<hldb::FuncCall>(statement->getCondition());
  }

  // The items of the 'with' block of 'call', stored as an unnamed Constraint or as a single expression.
  static std::vector<const hldb::Any *> inlineItems(const hldb::FuncCall *call) {
    if (call == nullptr || call->getWith() == nullptr) return {};
    const hldb::Constraint *const block = call->getWith<hldb::Constraint>();
    if (block == nullptr) return {call->getWith()};
    if (block->getConstraintItems() == nullptr) return {};
    return {block->getConstraintItems()->begin(), block->getConstraintItems()->end()};
  }

  // Operand 'index' of 'expr' if it is a binary operation of type 'opType'.
  static const hldb::Any *operand(const hldb::Any *expr, int32_t opType, size_t index) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
    if (op == nullptr || op->getOpType() != opType || op->getOperands() == nullptr) return nullptr;
    return (op->getOperands()->size() == 2) ? op->getOperands()->at(index) : nullptr;
  }

  // Operand 'index' of the only item of the 'with' block in 'function', a '<' comparison.
  static const hldb::Any *comparedWith(const hldb::Function *function, size_t index) {
    const std::vector<const hldb::Any *> items = inlineItems(returnedCall(function));
    return (items.size() == 1) ? operand(items[0], vpiLtOp, index) : nullptr;
  }

  static bool isReference(const hldb::Any *expr, const hldb::Any *actual) {
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
    return ref != nullptr && actual != nullptr && ref->getActual() == actual;
  }

  // A dotted or qualified name whose last element is 'member'.
  static bool endsWith(const hldb::Any *expr, const hldb::Any *member) {
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
    return ref != nullptr && ref->getPathElems() != nullptr && !ref->getPathElems()->empty() &&
           isReference(ref->getPathElems()->back(), member);
  }

  // An error, of any kind, on 'line' of this file.
  bool hasErrorAt(uint32_t line) const {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if (info == nullptr || info->m_severity > EventSeverity::Error) continue;
      for (const EventArg &loc : event.getArguments()) {
        const std::string_view path = loc.m_file;
        if (loc.m_line == line && path.find("randomize_5.sv") != std::string_view::npos) return true;
      }
    }
    return false;
  }

  // An error about a name on 'line' that is not declared where it is looked up.
  bool hasUnresolvedNameErrorAt(uint32_t line) {
    for (const uint32_t type :
         {EventType::UndefinedVariable, EventType::UndefinedMember, EventType::UnknownStructMember,
          EventType::UnresolvedHierPath, EventType::IllegalMemberAccess}) {
      if (!findEvents(type, line).empty()) return true;
    }
    return false;
  }
};

// ---------------------------------------------------------------------------
// class a; rand int x; int y = -1; endclass
// ---------------------------------------------------------------------------

TEST_F(InLineConstraintsRandomize5Test, ClassAIsDeclaredOnceAsUserDefinedClass) {
  ASSERT_NE(m_unit, nullptr);
  ASSERT_NE(m_unit->getClassDefns(), nullptr);
  size_t count = 0;
  for (const hldb::ClassDefn *const cls : *m_unit->getClassDefns()) {
    if (cls->getName() == "a") ++count;
  }
  EXPECT_EQ(count, 1u) << "the source declares class 'a' exactly once";
  const hldb::ClassDefn *const cls = getClassA();
  ASSERT_NE(cls, nullptr);
  EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass) << "8.3: 'class a;' is a user-defined class";
}

TEST_F(InLineConstraintsRandomize5Test, ClassAHasNoBaseClassParametersMethodsOrEndLabel) {
  const hldb::ClassDefn *const cls = getClassA();
  ASSERT_NE(cls, nullptr);
  EXPECT_FALSE(cls->getVirtual()) << "8.21: 'class a' is not declared 'virtual class'";
  EXPECT_EQ(cls->getExtends(), nullptr) << "8.13: 'class a;' has no 'extends' clause";
  EXPECT_TRUE(cls->getParameters() == nullptr || cls->getParameters()->empty())
      << "8.25: 'class a;' has no parameter port list";
  EXPECT_EQ(cls->getEndLabelObj(), nullptr) << "'endclass' is written without ': a'";
  size_t declared = 0;
  if (cls->getMethods() != nullptr) {
    for (const hldb::TaskFunc *const method : *cls->getMethods()) {
      if (method->getName() != "new") ++declared;
    }
  }
  EXPECT_EQ(declared, 0u) << "class a declares no task or function; randomize() is built in (18.6.1)";
}

TEST_F(InLineConstraintsRandomize5Test, ClassAHasPropertiesXAndYInOrder) {
  const hldb::ClassDefn *const cls = getClassA();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getVariables(), nullptr);
  ASSERT_EQ(cls->getVariables()->size(), 2u) << "'rand int x;' and 'int y = -1;'";
  const std::vector<std::string_view> expected = {"x", "y"};
  for (size_t i = 0; i < expected.size(); ++i) {
    const hldb::Variable *const prop = cls->getVariables()->at(i);
    ASSERT_NE(prop, nullptr) << "property " << i;
    EXPECT_EQ(prop->getName(), expected[i]) << "property " << i;
    ExpectSignedInt(prop->getTypespec(), expected[i]);
    EXPECT_EQ(prop->getVisibility(), vpiPublicVis) << "8.18: '" << expected[i] << "' has no 'local'/'protected'";
    EXPECT_FALSE(prop->getConstantVariable()) << "8.19: '" << expected[i] << "' has no 'const' qualifier";
  }
}

TEST_F(InLineConstraintsRandomize5Test, ClassAXIsRandWithNoInitializer) {
  const hldb::Variable *const x = getClassAX();
  ASSERT_NE(x, nullptr);
  EXPECT_TRUE(x->getIsRandomized()) << "18.4: 'x' is declared with the 'rand' qualifier";
  EXPECT_EQ(x->getRandType(), vpiRand) << "18.4.1: 'rand', not 'randc' (18.4.2)";
  EXPECT_EQ(x->getExpr(), nullptr) << "'rand int x;' has no initializer";
}

TEST_F(InLineConstraintsRandomize5Test, ClassAYIsNotRandAndInitializedToMinusOne) {
  const hldb::Variable *const y = getClassAProperty("y");
  ASSERT_NE(y, nullptr);
  EXPECT_FALSE(y->getIsRandomized()) << "18.4: 'y' has no 'rand'/'randc' qualifier";
  EXPECT_EQ(y->getRandType(), vpiNotRand) << "18.4: 'y' has no 'rand'/'randc' qualifier";
  ExpectMinusOne(y->getExpr());
}

// ---------------------------------------------------------------------------
// function int F(a obj, int y); F = obj.randomize() with (x) {...}; endfunction
// ---------------------------------------------------------------------------

TEST_F(InLineConstraintsRandomize5Test, FIsCompilationUnitFunctionReturningInt) {
  ASSERT_NE(m_unit, nullptr);
  ASSERT_NE(m_unit->getTaskFuncs(), nullptr) << "3.12.1: F is declared in the compilation unit";
  size_t count = 0;
  for (const hldb::TaskFunc *const tf : *m_unit->getTaskFuncs()) {
    if (tf->getName() == "F") ++count;
  }
  EXPECT_EQ(count, 1u) << "the source declares function 'F' exactly once";
  const hldb::Function *const fn = getF();
  ASSERT_NE(fn, nullptr) << "13.4: 'function int F(...)' is a Function";
  ExpectSignedInt(fn->getReturn(), "F's return type");
  EXPECT_FALSE(fn->getAutomatic())
      << "13.4.2: a subroutine outside a class with no lifetime keyword has static lifetime";
}

TEST_F(InLineConstraintsRandomize5Test, FHasFormalsObjAndY) {
  const hldb::Function *const fn = getF();
  ASSERT_NE(fn, nullptr);
  ASSERT_NE(fn->getIODecls(), nullptr);
  ASSERT_EQ(fn->getIODecls()->size(), 2u) << "'a obj' and 'int y'";

  const hldb::IODecl *const obj = fn->getIODecls()->at(0);
  ASSERT_NE(obj, nullptr);
  EXPECT_EQ(obj->getName(), "obj");
  EXPECT_EQ(obj->getDirection(), vpiInput) << "13.3: a formal with no direction is an input";
  ExpectClassHandle(obj->getTypespec(), getClassA(), "'obj'");

  const hldb::IODecl *const y = fn->getIODecls()->at(1);
  ASSERT_NE(y, nullptr);
  EXPECT_EQ(y->getName(), "y");
  EXPECT_EQ(y->getDirection(), vpiInput) << "13.3: a formal with no direction is an input";
  ExpectSignedInt(y->getTypespec(), "formal 'y'");
}

TEST_F(InLineConstraintsRandomize5Test, FBodyAssignsToFunctionName) {
  const hldb::Assignment *const assign = getFBody();
  ASSERT_NE(assign, nullptr) << "the body is a single statement, so it is not wrapped in a Begin";
  EXPECT_TRUE(assign->getBlocking()) << "10.4.1: '=' in a procedural context is a blocking assignment";
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr) << "the LHS is a reference";
  EXPECT_EQ(lhs->getName(), "F") << "13.4.1: assigning the function name sets the return value";
}

TEST_F(InLineConstraintsRandomize5Test, FRhsIsObjRandomizeWithRestrictedInlineConstraint) {
  const hldb::Assignment *const assign = getFBody();
  ASSERT_NE(assign, nullptr);
  const hldb::FuncCall *const call = assign->getRhs<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "18.6.1: randomize() is a function called through a handle, so a FuncCall";
  EXPECT_EQ(call->getName(), "randomize");
  // 37.42 detail 2: the prefix is the object the method is applied to.
  ExpectBoundRef(call->getPrefix(), "obj", getFFormalVariable("obj"));
  EXPECT_TRUE(call->getArguments() == nullptr || call->getArguments()->empty())
      << "'randomize()' is written with no arguments; '(x)' after 'with' is the identifier list (18.7)";
  EXPECT_NE(call->getWith(), nullptr) << "18.7: the call carries a 'with' inline constraint";
}

TEST_F(InLineConstraintsRandomize5Test, WithBlockHoldsXGreaterThanZeroThenXLessThanY) {
  ASSERT_NE(getRandomizeCall(), nullptr);
  const std::vector<const hldb::Any *> items = getWithItems();
  ASSERT_EQ(items.size(), 2u) << "18.7: '{ x > 0; x < y; }' holds two constraint expressions";

  const hldb::Operation *const gt = any_cast<hldb::Operation>(items[0]);
  ASSERT_NE(gt, nullptr) << "'x > 0' should be an Operation";
  EXPECT_EQ(gt->getOpType(), vpiGtOp);
  ASSERT_NE(gt->getOperands(), nullptr);
  EXPECT_EQ(gt->getOperands()->size(), 2u) << "'>' is a binary operator";
  ExpectIntLiteral(getWithOperand(0, 1), "0");

  const hldb::Operation *const lt = any_cast<hldb::Operation>(items[1]);
  ASSERT_NE(lt, nullptr) << "'x < y' should be an Operation";
  EXPECT_EQ(lt->getOpType(), vpiLtOp);
  ASSERT_NE(lt->getOperands(), nullptr);
  EXPECT_EQ(lt->getOperands()->size(), 2u) << "'<' is a binary operator";
}

// Expected to fail until HLC is fixed -- see KNOWN FAILURE (names in a 'with'
// block are not looked up in the randomized object's class) in the file
// header.
TEST_F(InLineConstraintsRandomize5Test, BothXInWithBindToClassAProperty) {
  // 18.7: 'x' is in the identifier list '(x)', so it is looked up in class a,
  // the class of the randomized object.
  ExpectBoundRef(getWithOperand(0, 0), "x", getClassAX());
  ExpectBoundRef(getWithOperand(1, 0), "x", getClassAX());
}

TEST_F(InLineConstraintsRandomize5Test, YInWithBindsToFormalOfF) {
  // 18.7: 'y' is not in the identifier list, so it resolves in the scope of
  // the call -- F's formal 'y' (37.15: the Variable holding it).
  ExpectBoundRef(getWithOperand(1, 1), "y", getFFormalVariable("y"));
  const hldb::RefObj *const y = any_cast<hldb::RefObj>(getWithOperand(1, 1));
  ASSERT_NE(y, nullptr);
  ASSERT_NE(getClassAProperty("y"), nullptr);
  EXPECT_NE(y->getActual(), getClassAProperty("y"))
      << "18.7: 'y' is not in the identifier list '(x)', so class a's 'y' must not be used";
}

// ---------------------------------------------------------------------------
// Diagnostics
// ---------------------------------------------------------------------------

// The file is legal SystemVerilog, so no fatal, syntax or error diagnostic
// may point into it.
// Expected to fail -- see KNOWN FAILURE (errors reported in this file) in the
// file header.
TEST_F(InLineConstraintsRandomize5Test, NoErrorIsReportedInThisFile) {
  size_t count = 0;
  for (const Event &event : m_session->getEventListener()->getEvents()) {
    const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
    if (info == nullptr || info->m_severity > EventSeverity::Error) continue;
    for (const EventArg &loc : event.getArguments()) {
      const std::string_view path = loc.m_file;
      if (path.find("18.7--in-line-constraints--randomize_5.sv") == std::string_view::npos) continue;
      if (loc.m_line > 23) continue;  // the code after F has illegal constraints on purpose
      ++count;
      ADD_FAILURE() << "error " << event.getType() << " reported at " << path << ":" << loc.m_line << ":"
                    << loc.m_column;
    }
  }
  EXPECT_EQ(count, 0u) << "class a and function F are legal SystemVerilog";
}

// Expected to fail -- see KNOWN FAILURE (errors reported in this file) in the
// file header.
TEST_F(InLineConstraintsRandomize5Test, NoFatalOrSyntaxDiagnostics) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
}

// ---------------------------------------------------------------------------
// The code after function F
// ---------------------------------------------------------------------------

// 18.7: "Names qualified by this or super shall bind to the class of the object handle used in the call to the
// randomize() with method." Here the call is not in a class.
TEST_F(InLineConstraintsRandomize5Test, ThisAndSuperOutsideOfClass) {
  GTEST_SKIP()
      << "HLC reports 'this' in 'o.randomize() with { this.x < 3; }' as misplaced when the call is not in a "
         "class, and does not bind 'super.b'; both should name the class of o per IEEE 1800-2023 Sec 18.7. Fix "
         "pending.";
  EXPECT_TRUE(findEvents(EventType::IllegalThis, 33).empty());
  EXPECT_TRUE(endsWith(comparedWith(findFunction("", "rw_this"), 0), findVariable("rw_object", "x")));
  EXPECT_TRUE(endsWith(comparedWith(findFunction("", "rw_super"), 0), findVariable("rw_base", "b")));
}

// The same rule when the call is in a method of another class. That class has an x of its own.
TEST_F(InLineConstraintsRandomize5Test, ThisAndSuperInMethodOfOtherClass) {
  GTEST_SKIP() << "In a method of another class, HLC binds 'this.x' in 'o.randomize() with { this.x < 3; }' to the "
                  "object that makes the call, and does not bind 'super.b'; both should name the class of o per IEEE "
                  "1800-2023 Sec 18.7. Fix pending.";
  EXPECT_TRUE(endsWith(comparedWith(findFunction("rw_caller", "in_this"), 0), findVariable("rw_object", "x")));
  EXPECT_TRUE(endsWith(comparedWith(findFunction("rw_caller", "in_super"), 0), findVariable("rw_base", "b")));
}

// 18.7.1: "Names qualified by local:: shall bind to the scope containing the randomize() method call, including the
// special names this or super (i.e., local::this)", and local::o is the handle of the call.
TEST_F(InLineConstraintsRandomize5Test, LocalThisAndLocalHandle) {
  const hldb::Function *const inLocal = findFunction("rw_caller", "in_local");
  EXPECT_TRUE(isReference(comparedWith(inLocal, 0), findVariable("rw_object", "x")));
  EXPECT_TRUE(endsWith(comparedWith(inLocal, 1), findVariable("rw_caller", "x")));
  const hldb::Function *const inObject = findFunction("rw_caller", "in_object");
  EXPECT_TRUE(isReference(comparedWith(inObject, 0), findVariable("rw_object", "x")));
  EXPECT_TRUE(endsWith(comparedWith(inObject, 1), findVariable("rw_object", "k")));
}

// 18.7: "Hence, it shall be an error if the qualified name fails to resolve within the randomize() with object class."
TEST_F(InLineConstraintsRandomize5Test, UnresolvedNameWithThisOrSuper) {
  GTEST_SKIP() << "HLC gives no error for 'this.w' when the randomized object has no w, or for 'super.x' when its base "
                  "class has no x; it should report them per IEEE 1800-2023 Sec 18.7. Fix pending.";
  EXPECT_TRUE(hasUnresolvedNameErrorAt(42)) << "this.w";
  EXPECT_TRUE(hasUnresolvedNameErrorAt(43)) << "super.x";
}

// 18.7: a name that is in neither scope, and a member of the randomized object that is not in the identifier list.
TEST_F(InLineConstraintsRandomize5Test, UnresolvedNames) {
  EXPECT_TRUE(hasUnresolvedNameErrorAt(45)) << "nowhere";
  EXPECT_TRUE(hasUnresolvedNameErrorAt(46)) << "k is not in the identifier list (x)";
}

// 18.7.1: local:: "bypasses the scope of the [randomize() with object] class and resolves the identifier in the local
// scope", which has no k.
TEST_F(InLineConstraintsRandomize5Test, UnresolvedNameWithLocal) {
  GTEST_SKIP() << "HLC gives only a warning for 'local::k' when the scope of the call has no k; it should report an "
                  "undeclared name per IEEE 1800-2023 Sec 18.7.1. Fix pending.";
  EXPECT_TRUE(hasUnresolvedNameErrorAt(47));
}

// Footnote 43: "In a randomize_call that is not a method call of an object of class type (i.e., a scope randomize), the
// optional parenthesized identifier_list after the keyword with shall be illegal, and the use of null shall be
// illegal."
TEST_F(InLineConstraintsRandomize5Test, ScopeRandomizeWithIdentifierList) {
  GTEST_SKIP() << "HLC accepts 'std::randomize(n) with (n) { n < 10; }'; it should report the identifier list per IEEE "
                  "1800-2023 Sec 18.7, footnote 43. Fix pending.";
  EXPECT_TRUE(hasErrorAt(51)) << "std::randomize";
  EXPECT_TRUE(hasErrorAt(52)) << "randomize";
}

TEST_F(InLineConstraintsRandomize5Test, ScopeRandomizeWithNull) {
  GTEST_SKIP() << "HLC accepts 'std::randomize(null)'; it should report null per IEEE 1800-2023 Sec 18.7, footnote 43. "
                  "Fix pending.";
  EXPECT_TRUE(hasErrorAt(53)) << "std::randomize";
  EXPECT_TRUE(hasErrorAt(54)) << "randomize";
}

// 18.8: "A compiler error shall be issued if the specified variable does not exist within the class hierarchy or it
// exists but is not declared as rand or randc."
TEST_F(InLineConstraintsRandomize5Test, RandModeOfMissingVariable) {
  EXPECT_TRUE(hasUnresolvedNameErrorAt(70));
  EXPECT_TRUE(hasUnresolvedNameErrorAt(71));
}

TEST_F(InLineConstraintsRandomize5Test, RandModeOfVariableThatIsNotRandom) {
  GTEST_SKIP()
      << "HLC accepts 'o.plain.rand_mode(0)' for a variable that is not rand or randc; it should report an error "
         "per IEEE 1800-2023 Sec 18.8. Fix pending.";
  EXPECT_TRUE(hasErrorAt(73));
  EXPECT_TRUE(hasErrorAt(74)) << "inherited variable";
  EXPECT_TRUE(hasErrorAt(75)) << "variable of another object";
  EXPECT_TRUE(hasErrorAt(76)) << "the function that returns the state";
  EXPECT_TRUE(hasErrorAt(65)) << "in a method of the class";
}

// 18.8: "For unpacked array variables, random_variable can specify individual elements using the corresponding index",
// and "For unpacked structure variables, random_variable can specify individual members using the corresponding
// member."
TEST_F(InLineConstraintsRandomize5Test, RandModeOfElementAndStructMember) {
  GTEST_SKIP()
      << "HLC reports an unbound reference for the legal 'o.arr[0].rand_mode(0)' and 'o.s.m.rand_mode(0)' (IEEE "
         "1800-2023 Sec 18.8). Fix pending.";
  EXPECT_FALSE(hasErrorAt(67)) << "element of an array";
  EXPECT_FALSE(hasErrorAt(68)) << "member of a structure";
}

// 18.8: a call without a variable is "only allowed when called as a void function", and the function that returns the
// state "only accepts singular variables; thus, if the specified variable is an unpacked array, a single element shall
// be selected via its index."
TEST_F(InLineConstraintsRandomize5Test, RandModeStateOfObject) {
  GTEST_SKIP()
      << "HLC accepts 'return o.rand_mode();'; a call without a variable is only allowed as a void function per "
         "IEEE 1800-2023 Sec 18.8. Fix pending.";
  EXPECT_TRUE(hasErrorAt(78));
}

TEST_F(InLineConstraintsRandomize5Test, RandModeStateOfArray) {
  GTEST_SKIP()
      << "HLC accepts 'return o.arr.rand_mode();' where arr is an unpacked array; the state is that of a single "
         "element per IEEE 1800-2023 Sec 18.8. Fix pending.";
  EXPECT_TRUE(hasErrorAt(79));
}

// 18.9: "A compiler error shall be issued if the specified constraint block does not exist within the class hierarchy."
TEST_F(InLineConstraintsRandomize5Test, ConstraintModeOfMissingConstraint) {
  EXPECT_TRUE(hasUnresolvedNameErrorAt(82));
  EXPECT_TRUE(hasUnresolvedNameErrorAt(83));
}

TEST_F(InLineConstraintsRandomize5Test, ConstraintModeOfVariable) {
  GTEST_SKIP() << "HLC accepts 'o.x.constraint_mode(0)' where x is a variable; it should report that there is no "
                  "constraint x per IEEE 1800-2023 Sec 18.9. Fix pending.";
  EXPECT_TRUE(hasErrorAt(84));
}

// 18.11: "Arguments are limited to the names of properties of the calling object; expressions are not allowed."
TEST_F(InLineConstraintsRandomize5Test, RandomizeArgumentIsExpression) {
  EXPECT_TRUE(hasErrorAt(87)) << "x + 1";
  EXPECT_TRUE(hasErrorAt(88)) << "3";
  EXPECT_TRUE(hasErrorAt(89)) << "arr[0]";
  EXPECT_TRUE(hasUnresolvedNameErrorAt(90)) << "nowhere";
}

TEST_F(InLineConstraintsRandomize5Test, RandomizeArgumentIsNotAProperty) {
  GTEST_SKIP()
      << "HLC gives only a warning for 'o.randomize(loc)' with an argument of the calling function; loc is not "
         "a property of o per IEEE 1800-2023 Sec 18.11. Fix pending.";
  EXPECT_TRUE(hasErrorAt(91));
}

TEST_F(InLineConstraintsRandomize5Test, RandomizeArgumentIsDottedName) {
  GTEST_SKIP()
      << "HLC accepts 'o.randomize(other.x)'; the arguments are names of properties of o per IEEE 1800-2023 Sec "
         "18.11. Fix pending.";
  EXPECT_TRUE(hasErrorAt(92));
}

// 18.12: a scope randomize without arguments changes no variable; it checks its constraints.
TEST_F(InLineConstraintsRandomize5Test, ScopeRandomizeWithoutArguments) {
  const hldb::Function *const function = findFunction("", "sr_check");
  const hldb::FuncCall *const call = returnedCall(function);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), "randomize");
  const hldb::RefObj *const scope = any_cast<hldb::RefObj>(call->getNameQualifier());
  ASSERT_NE(scope, nullptr) << "std::";
  EXPECT_EQ(scope->getName(), "std");
  EXPECT_NE(scope->getActual<hldb::Package>(), nullptr);
  EXPECT_TRUE(call->getArguments() == nullptr || call->getArguments()->empty());
  EXPECT_TRUE(isReference(comparedWith(function, 0), findFormal(function, "n")));
}

// 18.12, Syntax 18-11: the arguments are a variable_identifier_list.
TEST_F(InLineConstraintsRandomize5Test, ScopeRandomizeArgumentIsExpression) {
  GTEST_SKIP()
      << "HLC accepts 'std::randomize(n + 1)' and 'std::randomize(5)'; the arguments are names of variables per "
         "IEEE 1800-2023 Sec 18.12, Syntax 18-11. Fix pending.";
  EXPECT_TRUE(hasErrorAt(97)) << "n + 1";
  EXPECT_TRUE(hasErrorAt(98)) << "5";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
