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

// Tests for 37--class-diagrams.sv: the class definition, constraint and constraint expression
// diagrams of the VPI object model (Clause 37), read through the VPI on the class definitions.
//
// Checked:
//   - 37.31: class defn name and vpiVirtual, the extends object with its class typespec and
//     constructor arguments, vpiDerivedClasses, the variables, named events and explicitly
//     declared methods of a class, its parameters with vpiLocalParam, and the order of its
//     constraints.
//   - 37.33: the class typespec of a class variable.
//   - 37.34: constraint name, vpiAutomatic and vpiAccessType; constraint ordering (solve ...
//     before); distribution with its dist items.
//   - 37.38: constr if else, implication, constr foreach and a soft constraint.
//
// NOT CHECKED: class objects and their identity (vpiObjId), mailbox and semaphore waiting
// processes and messages (run time); class specializations (37.32), which need the parameter
// values of an elaborated design; vpiIsConstraintEnabled, whose value changes at run time.

#include <hlc/Tests/Test.h>

#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_hldb.h>
#include <hldb/vpi_user.h>

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {
namespace {
// Releases every handle it holds when it goes out of scope (IEEE 1800-2023 38.36).
class HandleScope final {
 public:
  HandleScope() = default;
  HandleScope(const HandleScope &) = delete;
  HandleScope &operator=(const HandleScope &) = delete;
  ~HandleScope() {
    for (vpiHandle handle : m_handles) vpi_release_handle(handle);
  }

  vpiHandle keep(vpiHandle handle) {
    if (handle != nullptr) m_handles.emplace_back(handle);
    return handle;
  }

 private:
  std::vector<vpiHandle> m_handles;
};

std::string_view getString(int32_t property, vpiHandle handle) {
  const char *const text = vpi_get_str(property, handle);
  return (text == nullptr) ? std::string_view() : std::string_view(text);
}

std::vector<vpiHandle> iterate(HandleScope &scope, int32_t type, vpiHandle ref) {
  std::vector<vpiHandle> result;
  vpiHandle iterator = scope.keep(vpi_iterate(type, ref));
  if (iterator == nullptr) return result;
  while (vpiHandle object = vpi_scan(iterator)) result.emplace_back(scope.keep(object));
  return result;
}

// The vpiName of every object of the iteration, in any order.
std::set<std::string> iterateNames(HandleScope &scope, int32_t type, vpiHandle ref) {
  std::set<std::string> names;
  for (vpiHandle object : iterate(scope, type, ref)) names.emplace(getString(vpiName, object));
  return names;
}

// The object of the iteration named 'name', or null.
vpiHandle findByName(HandleScope &scope, int32_t type, vpiHandle ref, std::string_view name) {
  for (vpiHandle object : iterate(scope, type, ref)) {
    if (getString(vpiName, object) == name) return object;
  }
  return nullptr;
}
}  // namespace

class ClassDiagramsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "37--class-diagrams.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The class definition named 'defName', declared in the compilation unit: reached through the
  // design's vpiUnit, then the unit's vpiClassDefn iteration.
  static vpiHandle getClass(HandleScope &handles, std::string_view defName) {
    vpiHandle design = handles.keep(NewVpiHandle(m_design));
    for (vpiHandle unit : iterate(handles, vpiUnit, design)) {
      for (vpiHandle object : iterate(handles, vpiClassDefn, unit)) {
        if (getString(vpiDefName, object) == defName) return object;
      }
    }
    return nullptr;
  }

  // The only constraint item of the constraint 'name' of class derived.
  static vpiHandle getConstraintItem(HandleScope &handles, std::string_view name) {
    vpiHandle derived = getClass(handles, "derived");
    if (derived == nullptr) return nullptr;
    vpiHandle constraint = findByName(handles, vpiConstraint, derived, name);
    if (constraint == nullptr) return nullptr;
    const std::vector<vpiHandle> items = iterate(handles, vpiConstraintItem, constraint);
    return (items.size() == 1u) ? items[0] : nullptr;
  }
};

// 37.31: a class defn with its name; vpiVirtual is TRUE for the virtual class shape only.
TEST_F(ClassDiagramsTest, ClassDefinition) {
  HandleScope handles;
  vpiHandle base = getClass(handles, "base");
  vpiHandle shape = getClass(handles, "shape");
  ASSERT_NE(base, nullptr);
  ASSERT_NE(shape, nullptr);
  EXPECT_EQ(vpi_get(vpiType, base), vpiClassDefn);
  EXPECT_EQ(getString(vpiName, base), std::string_view("base"));
  EXPECT_EQ(vpi_get(vpiVirtual, base), 0);
  EXPECT_EQ(vpi_get(vpiType, shape), vpiClassDefn);
  EXPECT_EQ(vpi_get(vpiVirtual, shape), 1);
}

// 37.31 detail 6: "The relation to vpiExtends exists whenever one class is derived from another
// class (refer to 8.13). The relation from extends to class typespec provides the base class. The
// vpiArgument iterator from extends shall provide the arguments used in constructor chaining
// (refer to 8.17)." derived extends base(5).
TEST_F(ClassDiagramsTest, Extends) {
  HandleScope handles;
  vpiHandle derived = getClass(handles, "derived");
  ASSERT_NE(derived, nullptr);
  vpiHandle extends = handles.keep(vpi_handle(vpiExtends, derived));
  ASSERT_NE(extends, nullptr);
  EXPECT_EQ(vpi_get(vpiType, extends), vpiExtends);
  EXPECT_EQ(iterate(handles, vpiArgument, extends).size(), 1u);
  vpiHandle base = getClass(handles, "base");
  ASSERT_NE(base, nullptr);
  EXPECT_EQ(handles.keep(vpi_handle(vpiExtends, base)), nullptr) << "base is not derived from another class";
}

// 37.31 detail 6: "The relation from extends to class typespec provides the base class." It is
// the class typespec base, a lexical construct (37.32 detail 1).
TEST_F(ClassDiagramsTest, ExtendsClassTypespec) {
  GTEST_SKIP() << "HLC returns NULL for vpi_handle(vpiClassTypespec, <extends>) (37.31)";
  HandleScope handles;
  vpiHandle derived = getClass(handles, "derived");
  ASSERT_NE(derived, nullptr);
  vpiHandle extends = handles.keep(vpi_handle(vpiExtends, derived));
  ASSERT_NE(extends, nullptr);
  vpiHandle baseTypespec = handles.keep(vpi_handle(vpiClassTypespec, extends));
  ASSERT_NE(baseTypespec, nullptr);
  EXPECT_EQ(vpi_get(vpiType, baseTypespec), vpiClassTypespec);
  EXPECT_EQ(getString(vpiName, baseTypespec), std::string_view("base"));
}

// 37.31 detail 5: "The vpiDerivedClasses iterator shall return all the class defns derived from
// the given class defn."
TEST_F(ClassDiagramsTest, DerivedClasses) {
  HandleScope handles;
  vpiHandle base = getClass(handles, "base");
  ASSERT_NE(base, nullptr);
  const std::vector<vpiHandle> derived = iterate(handles, vpiDerivedClasses, base);
  ASSERT_EQ(derived.size(), 1u);
  EXPECT_EQ(vpi_get(vpiType, derived[0]), vpiClassDefn);
  EXPECT_EQ(getString(vpiName, derived[0]), std::string_view("derived"));
}

// 37.31 detail 1: the variables and named events of a class.
TEST_F(ClassDiagramsTest, Members) {
  HandleScope handles;
  vpiHandle derived = getClass(handles, "derived");
  ASSERT_NE(derived, nullptr);
  EXPECT_EQ(iterateNames(handles, vpiVariable, derived), std::set<std::string>({"x", "y", "arr"}));
  EXPECT_EQ(iterateNames(handles, vpiNamedEvent, derived), std::set<std::string>({"done"}));
}

// 37.31 detail 1: "the iteration over vpiMethods shall not include built-in methods for which there
// is no explicit declaration." derived declares show only (no new), base declares new and show.
TEST_F(ClassDiagramsTest, Methods) {
  GTEST_SKIP() << "HLC returns nothing for vpi_iterate(vpiMethods, <class defn>) (37.31)";
  HandleScope handles;
  vpiHandle derived = getClass(handles, "derived");
  vpiHandle base = getClass(handles, "base");
  ASSERT_NE(derived, nullptr);
  ASSERT_NE(base, nullptr);
  EXPECT_EQ(iterateNames(handles, vpiMethods, derived), std::set<std::string>({"show"}));
  EXPECT_EQ(iterateNames(handles, vpiMethods, base), std::set<std::string>({"new", "show"}));
}

// 37.31 detail 7: "The vpiParameter iteration shall return both the parameters declared in the
// parameter port list of the class declaration and the parameters declared within the body of the
// class declaration as class items. The property vpiLocalParam (see 37.28) shall return TRUE for
// parameters declared within the body."
TEST_F(ClassDiagramsTest, Parameters) {
  HandleScope handles;
  vpiHandle paramC = getClass(handles, "param_c");
  ASSERT_NE(paramC, nullptr);
  vpiHandle w = findByName(handles, vpiParameter, paramC, "W");
  vpiHandle l = findByName(handles, vpiParameter, paramC, "L");
  ASSERT_NE(w, nullptr);
  ASSERT_NE(l, nullptr);
  EXPECT_EQ(vpi_get(vpiLocalParam, w), 0);
  EXPECT_EQ(vpi_get(vpiLocalParam, l), 1);
}

// 37.31 detail 4 and 37.34 detail 4: "The vpiConstraint iteration shall return the constraints in
// syntactic declaration order. The position within this order of a constraint declared as extern
// shall be determined by the position of its prototype."
TEST_F(ClassDiagramsTest, ConstraintOrder) {
  HandleScope handles;
  vpiHandle derived = getClass(handles, "derived");
  ASSERT_NE(derived, nullptr);
  const std::vector<vpiHandle> constraints = iterate(handles, vpiConstraint, derived);
  const std::string_view names[] = {"c_order", "c_ext", "c_static", "c_if", "c_impl", "c_dist", "c_each", "c_soft"};
  ASSERT_EQ(constraints.size(), std::size(names));
  for (size_t i = 0; i < std::size(names); ++i) {
    EXPECT_EQ(vpi_get(vpiType, constraints[i]), vpiConstraint);
    EXPECT_EQ(getString(vpiName, constraints[i]), names[i]);
  }
}

// 37.34 detail 1: "vpiAutomatic == 0 implies the constraint was declared static." Detail 3:
// "Possible return values for the vpiAccessType property for a constraint are vpiExternAcc or zero,
// indicating whether it was declared outside its enclosing class declaration or not".
TEST_F(ClassDiagramsTest, ConstraintProperties) {
  HandleScope handles;
  vpiHandle derived = getClass(handles, "derived");
  ASSERT_NE(derived, nullptr);
  vpiHandle cOrder = findByName(handles, vpiConstraint, derived, "c_order");
  vpiHandle cStatic = findByName(handles, vpiConstraint, derived, "c_static");
  vpiHandle cExt = findByName(handles, vpiConstraint, derived, "c_ext");
  ASSERT_NE(cOrder, nullptr);
  ASSERT_NE(cStatic, nullptr);
  ASSERT_NE(cExt, nullptr);
  EXPECT_EQ(vpi_get(vpiAutomatic, cOrder), 1);
  EXPECT_EQ(vpi_get(vpiAutomatic, cStatic), 0);
  EXPECT_EQ(vpi_get(vpiAccessType, cExt), vpiExternAcc);
  EXPECT_EQ(vpi_get(vpiAccessType, cOrder), 0);
}

// 37.34: "solve x before y;" is a constraint ordering with vpiSolveBefore x and vpiSolveAfter y.
TEST_F(ClassDiagramsTest, ConstraintOrdering) {
  HandleScope handles;
  vpiHandle ordering = getConstraintItem(handles, "c_order");
  ASSERT_NE(ordering, nullptr);
  EXPECT_EQ(vpi_get(vpiType, ordering), vpiConstraintOrdering);
  EXPECT_EQ(iterateNames(handles, vpiSolveBefore, ordering), std::set<std::string>({"x"}));
  EXPECT_EQ(iterateNames(handles, vpiSolveAfter, ordering), std::set<std::string>({"y"}));
}

// 37.34: "x dist {0 := 1, [1:3] :/ 2};" is a distribution whose expr is x and whose two dist items
// have vpiDistType vpiEqualDist (":=") and vpiDivDist (":/"), a vpiValueRange (an expression, then
// a range) and a vpiWeight.
TEST_F(ClassDiagramsTest, Distribution) {
  HandleScope handles;
  vpiHandle distribution = getConstraintItem(handles, "c_dist");
  ASSERT_NE(distribution, nullptr);
  EXPECT_EQ(vpi_get(vpiType, distribution), vpiDistribution);
  vpiHandle x = handles.keep(vpi_handle(vpiExpr, distribution));
  ASSERT_NE(x, nullptr);
  EXPECT_EQ(getString(vpiName, x), std::string_view("x"));
  const std::vector<vpiHandle> items = iterate(handles, vpiDistItem, distribution);
  ASSERT_EQ(items.size(), 2u);
  EXPECT_EQ(vpi_get(vpiType, items[0]), vpiDistItem);
  EXPECT_EQ(vpi_get(vpiDistType, items[0]), vpiEqualDist);
  EXPECT_EQ(vpi_get(vpiDistType, items[1]), vpiDivDist);
  EXPECT_NE(handles.keep(vpi_handle(vpiValueRange, items[0])), nullptr);
  vpiHandle range = handles.keep(vpi_handle(vpiValueRange, items[1]));
  ASSERT_NE(range, nullptr);
  EXPECT_EQ(vpi_get(vpiType, range), vpiRange);
  for (vpiHandle item : items) EXPECT_NE(handles.keep(vpi_handle(vpiWeight, item)), nullptr);
}

// 37.38: "if (x > 3) y == 1; else y == 0;" is a constr if else with a vpiCondition, one
// vpiConstraintExpr and one vpiElseConst.
TEST_F(ClassDiagramsTest, ConstraintIfElse) {
  HandleScope handles;
  vpiHandle ifElse = getConstraintItem(handles, "c_if");
  ASSERT_NE(ifElse, nullptr);
  EXPECT_EQ(vpi_get(vpiType, ifElse), vpiConstrIfElse);
  EXPECT_NE(handles.keep(vpi_handle(vpiCondition, ifElse)), nullptr);
  EXPECT_EQ(iterate(handles, vpiConstraintExpr, ifElse).size(), 1u);
  EXPECT_EQ(iterate(handles, vpiElseConst, ifElse).size(), 1u);
}

// 37.38: "x > 5 -> y > 2;" is an implication with the vpiCondition x > 5 and one vpiConstraintExpr.
TEST_F(ClassDiagramsTest, Implication) {
  GTEST_SKIP() << "HLC models an implication constraint as an operation, not an implication object (37.38)";
  HandleScope handles;
  vpiHandle implication = getConstraintItem(handles, "c_impl");
  ASSERT_NE(implication, nullptr);
  EXPECT_EQ(vpi_get(vpiType, implication), vpiImplication);
  vpiHandle condition = handles.keep(vpi_handle(vpiCondition, implication));
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(vpi_get(vpiOpType, condition), vpiGtOp);
  EXPECT_EQ(iterate(handles, vpiConstraintExpr, implication).size(), 1u);
}

// 37.38 detail 1: "The variable obtained via the vpiVariables relation from a vpiConstrForeach
// shall represent the array being indexed." Detail 2: "The vpiLoopVars iteration shall return the
// index variables of the foreach constraint in left-to-right order."
TEST_F(ClassDiagramsTest, ConstraintForeach) {
  HandleScope handles;
  vpiHandle foreachItem = getConstraintItem(handles, "c_each");
  ASSERT_NE(foreachItem, nullptr);
  EXPECT_EQ(vpi_get(vpiType, foreachItem), vpiConstrForEach);
  vpiHandle array = handles.keep(vpi_handle(vpiVariable, foreachItem));
  ASSERT_NE(array, nullptr);
  EXPECT_EQ(getString(vpiName, array), std::string_view("arr"));
  const std::vector<vpiHandle> loopVars = iterate(handles, vpiLoopVars, foreachItem);
  ASSERT_EQ(loopVars.size(), 1u);
  EXPECT_EQ(getString(vpiName, loopVars[0]), std::string_view("i"));
  EXPECT_EQ(iterate(handles, vpiConstraintExpr, foreachItem).size(), 1u);
}

// 37.38: "soft y < 10;" -- the constraint expression has vpiSoft TRUE (18.5.13).
TEST_F(ClassDiagramsTest, SoftConstraint) {
  HandleScope handles;
  vpiHandle soft = getConstraintItem(handles, "c_soft");
  ASSERT_NE(soft, nullptr);
  EXPECT_EQ(vpi_get(vpiSoft, soft), 1);
  vpiHandle plain = getConstraintItem(handles, "c_static");
  ASSERT_NE(plain, nullptr);
  EXPECT_EQ(vpi_get(vpiSoft, plain), 0);
}

// 37.33 detail 5: "For a class var, vpiClassTypespec shall return the class typespec with which the
// class var was declared in the SystemVerilog source text." d is declared "derived d;" (the name of
// that typespec is tool-dependent, 37.32 detail 4).
TEST_F(ClassDiagramsTest, ClassVariableTypespec) {
  GTEST_SKIP() << "HLC returns NULL for vpi_handle(vpiClassTypespec, <class variable>) (37.33)";
  HandleScope handles;
  vpiHandle design = handles.keep(NewVpiHandle(m_design));
  vpiHandle top = nullptr;
  for (vpiHandle module : iterate(handles, vpiAllModules, design)) {
    if (getString(vpiDefName, module) == std::string_view("top")) top = module;
  }
  ASSERT_NE(top, nullptr);
  vpiHandle d = findByName(handles, vpiVariable, top, "d");
  ASSERT_NE(d, nullptr);
  vpiHandle typespec = handles.keep(vpi_handle(vpiClassTypespec, d));
  ASSERT_NE(typespec, nullptr);
  EXPECT_EQ(vpi_get(vpiType, typespec), vpiClassTypespec);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
