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

// Source under test: tests/Google/generic/class/class_test_53.sv
//
//   15: package mypkg;
//   16:   typedef int GlueType;
//   17:   class ModuleType #(parameter A); endclass
//   18: endpackage
//   19:
//   20: typedef int BrickType;
//   21: typedef int Ctype1;
//   22: typedef int Ctype2;
//   23:
//   24: parameter int N = 1;
//   25: parameter int M = 2;
//   26:
//   27: class param_types_as_class_item;
//   28:   parameter type AT = int;
//   29:   parameter type BT = BrickType;
//   30:   parameter type CT1 = Ctype1, CT2 = Ctype2;
//   31:   localparam type GT = mypkg::GlueType, GT2 = int;
//   32:   localparam type HT1 = int, HT2 = mypkg::ModuleType#(N+M);
//   33: endclass
//   34:
//   35: module test;
//   36: endmodule
//
// IEEE 1800-2023:
//   - Sec 8.3, A.1.9: a class_item may be a parameter_declaration or a
//     local_parameter_declaration; Sec 6.20.3: "parameter type" declares a
//     type parameter whose default is a data type.
//   - Sec 6.20.4: local parameters can be declared in a class body or in the
//     compilation-unit scope, and "In these contexts, the parameter keyword
//     shall be a synonym for the localparam keyword". So every one of AT..HT2
//     (the class has no parameter port list) and the compilation-unit N and M
//     are local parameters that cannot be overridden.
//   - Sec 3.12.1: param_types_as_class_item, BrickType, Ctype1, Ctype2, N and M
//     are declared in the compilation-unit scope.
//   - Sec 6.18, 26.3: BrickType, Ctype1, Ctype2 name compilation-unit
//     typedefs; mypkg::GlueType names the typedef GlueType of package mypkg.
//   - Sec 8.25: mypkg::ModuleType#(N+M) is the class ModuleType of package
//     mypkg specialized with A = N+M.
//
// Checked:
//   - The class is a user-defined class of the compilation unit; it declares
//     exactly the eight type parameters AT, BT, CT1, CT2, GT, GT2, HT1, HT2,
//     each a local parameter (Sec 6.20.4).
//   - AT, GT2 and HT1 default to int.
//   - BT, CT1 and CT2 default to the compilation-unit typedefs BrickType,
//     Ctype1 and Ctype2 (aliases of int).
//   - GT defaults to the typedef GlueType declared in package mypkg.
//   - HT2 defaults to a class type of ModuleType (the class declared in
//     mypkg), with one parameter assignment A = N + M whose operands are the
//     compilation-unit parameters N and M.
//   - The compilation-unit parameters N and M are local int parameters with
//     values 1 and 2.
//   - The file is legal: it compiles without errors.
//
// Not checked:
//   - The evaluated value of N + M (3) and the parameter A's own type: the
//     class ModuleType is never instantiated and nothing here evaluates A.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/type_parameter.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/unit.h>
#include <hldb/vpi_user.h>

#include <string>
#include <string_view>
#include <utility>

namespace hlc {

class ClassTest53Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_53.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *getClass() {
    return (m_unit == nullptr)
               ? nullptr
               : hldb::findByDefName<hldb::ClassDefn>("param_types_as_class_item", m_unit->getClassDefns());
  }

  static const hldb::Package *getPackage() {
    return hldb::findByDefName<hldb::Package>("mypkg", m_design->getAllPackages());
  }

  static const hldb::TypeParameter *getTypeParameter(std::string_view name) {
    const hldb::ClassDefn *const cls = getClass();
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::TypeParameter>(name, cls->getParameters());
  }

  // The data type a type parameter's default names, or nullptr.
  static const hldb::Typespec *getDefaultType(std::string_view name) {
    const hldb::TypeParameter *const parameter = getTypeParameter(name);
    return (parameter == nullptr) ? nullptr : hldb::getActual<hldb::Typespec>(parameter->getExpr());
  }

  // Checks that type parameter 'name' defaults to the compilation-unit typedef 'typedefName' (an alias of int).
  static void expectDefaultIsUnitTypedef(std::string_view name, std::string_view typedefName) {
    SCOPED_TRACE(std::string(name));
    ASSERT_NE(m_unit, nullptr);
    const hldb::Typespec *const type = getDefaultType(name);
    ASSERT_NE(type, nullptr) << "type parameter has no default type";
    ASSERT_EQ(type->getAnyType(), hldb::AnyType::TypedefTypespec);
    const hldb::Typedef *const td = static_cast<const hldb::TypedefTypespec *>(type)->getTypedef();
    ASSERT_NE(td, nullptr);
    EXPECT_EQ(td->getName(), typedefName);
    EXPECT_EQ(td, hldb::findByName<hldb::Typedef>(typedefName, m_unit->getTypedefs()))
        << "Sec 3.12.1: the typedef is the one declared in the compilation unit";
    const hldb::Typespec *const target = hldb::getTypedefTarget(type);
    ASSERT_NE(target, nullptr);
    EXPECT_EQ(target->getAnyType(), hldb::AnyType::IntTypespec);
  }
};

TEST_F(ClassTest53Test, ClassIsInCompilationUnit) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr) << "Sec 3.12.1: the class is declared in the compilation-unit scope";
  EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(cls->getExtends(), nullptr) << "Sec 8.13: no extends clause";
}

TEST_F(ClassTest53Test, ClassDeclaresEightTypeParameters) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getParameters(), nullptr);
  EXPECT_EQ(cls->getParameters()->size(), 8u);
  for (std::string_view name : {"AT", "BT", "CT1", "CT2", "GT", "GT2", "HT1", "HT2"}) {
    EXPECT_NE(getTypeParameter(name), nullptr) << "type parameter '" << name << "' not found";
  }
}

// Sec 6.20.4: in a class body, "parameter" is a synonym for "localparam".
TEST_F(ClassTest53Test, AllClassBodyParametersAreLocal) {
  for (std::string_view name : {"AT", "BT", "CT1", "CT2", "GT", "GT2", "HT1", "HT2"}) {
    const hldb::TypeParameter *const parameter = getTypeParameter(name);
    ASSERT_NE(parameter, nullptr) << "type parameter '" << name << "' not found";
    EXPECT_TRUE(parameter->getLocalParam())
        << "Sec 6.20.4: '" << name << "' is declared in a class body, so it is a local parameter";
  }
}

TEST_F(ClassTest53Test, IntDefaults) {
  for (std::string_view name : {"AT", "GT2", "HT1"}) {
    const hldb::Typespec *const type = getDefaultType(name);
    ASSERT_NE(type, nullptr) << "type parameter '" << name << "' has no default type";
    EXPECT_EQ(type->getAnyType(), hldb::AnyType::IntTypespec) << "'" << name << "' defaults to int";
  }
}

TEST_F(ClassTest53Test, BtDefaultsToBrickType) { expectDefaultIsUnitTypedef("BT", "BrickType"); }

// Two type parameters in one declaration, each with its own default.
TEST_F(ClassTest53Test, Ct1AndCt2DefaultToCtype1AndCtype2) {
  expectDefaultIsUnitTypedef("CT1", "Ctype1");
  expectDefaultIsUnitTypedef("CT2", "Ctype2");
}

// Sec 26.3: mypkg::GlueType names the typedef declared in package mypkg.
TEST_F(ClassTest53Test, GtDefaultsToPackageTypedefGlueType) {
  const hldb::Package *const pkg = getPackage();
  ASSERT_NE(pkg, nullptr) << "package 'mypkg' not found";
  const hldb::Typespec *const type = getDefaultType("GT");
  ASSERT_NE(type, nullptr) << "type parameter 'GT' has no default type";
  ASSERT_EQ(type->getAnyType(), hldb::AnyType::TypedefTypespec);
  const hldb::Typedef *const td = static_cast<const hldb::TypedefTypespec *>(type)->getTypedef();
  ASSERT_NE(td, nullptr);
  EXPECT_EQ(td->getName(), std::string_view("GlueType"));
  EXPECT_EQ(td, hldb::findByName<hldb::Typedef>("GlueType", pkg->getTypedefs()))
      << "the typedef is the one declared in package mypkg";
  const hldb::Typespec *const target = hldb::getTypedefTarget(type);
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->getAnyType(), hldb::AnyType::IntTypespec);
}

// Sec 8.25: mypkg::ModuleType#(N+M) is class ModuleType of mypkg, specialized with A = N+M.
TEST_F(ClassTest53Test, Ht2DefaultsToModuleTypeOfMypkg) {
  const hldb::Package *const pkg = getPackage();
  ASSERT_NE(pkg, nullptr) << "package 'mypkg' not found";
  const hldb::ClassDefn *const generic = hldb::findByDefName<hldb::ClassDefn>("ModuleType", pkg->getClassDefns());
  ASSERT_NE(generic, nullptr) << "class 'ModuleType' not found in package mypkg";

  const hldb::Typespec *const type = getDefaultType("HT2");
  ASSERT_NE(type, nullptr) << "type parameter 'HT2' has no default type";
  ASSERT_EQ(type->getAnyType(), hldb::AnyType::ClassTypespec);
  const hldb::ClassTypespec *const ct = static_cast<const hldb::ClassTypespec *>(type);
  EXPECT_EQ(ct->getDefName(), std::string_view("ModuleType"));

  const hldb::ClassDefn *const cls = ct->getClassDefn();
  ASSERT_NE(cls, nullptr) << "the class type is not bound to a class";
  EXPECT_EQ(cls->getDefName(), std::string_view("ModuleType"));
  const hldb::ClassDefn *const definition = cls->getIsSpecialization() ? cls->getSpecializedFrom() : cls;
  EXPECT_EQ(definition, generic) << "the class type names the class ModuleType declared in mypkg";
}

TEST_F(ClassTest53Test, Ht2AssignsNPlusMToA) {
  ASSERT_NE(m_unit, nullptr);
  const hldb::Typespec *const type = getDefaultType("HT2");
  ASSERT_NE(type, nullptr) << "type parameter 'HT2' has no default type";
  ASSERT_EQ(type->getAnyType(), hldb::AnyType::ClassTypespec);
  const hldb::ParamAssignCollection *const assigns = static_cast<const hldb::ClassTypespec *>(type)->getParamAssigns();
  ASSERT_NE(assigns, nullptr);
  ASSERT_EQ(assigns->size(), 1u) << "#(N+M) assigns the one parameter A";

  const hldb::ParamAssign *const assign = hldb::findByName<hldb::ParamAssign>("A", assigns);
  ASSERT_NE(assign, nullptr) << "Sec 8.25: the positional value N+M is assigned to A, the first class parameter";

  const hldb::Operation *const sum = assign->getRhs<hldb::Operation>();
  ASSERT_NE(sum, nullptr) << "the value of A is the expression N+M";
  EXPECT_EQ(sum->getOpType(), vpiAddOp);
  ASSERT_NE(sum->getOperands(), nullptr);
  ASSERT_EQ(sum->getOperands()->size(), 2u);
  // Operand order is the order written: N + M.
  const hldb::RefObj *const lhs = any_cast<hldb::RefObj>(sum->getOperands()->at(0));
  const hldb::RefObj *const rhs = any_cast<hldb::RefObj>(sum->getOperands()->at(1));
  ASSERT_NE(lhs, nullptr);
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("N"));
  EXPECT_EQ(rhs->getName(), std::string_view("M"));
  const hldb::Parameter *const n = hldb::findByName<hldb::Parameter>("N", m_unit->getParameters());
  const hldb::Parameter *const m = hldb::findByName<hldb::Parameter>("M", m_unit->getParameters());
  ASSERT_NE(n, nullptr);
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(lhs->getActual(), static_cast<const hldb::Any *>(n))
      << "Sec 3.12.1: N binds to the compilation-unit parameter";
  EXPECT_EQ(rhs->getActual(), static_cast<const hldb::Any *>(m))
      << "Sec 3.12.1: M binds to the compilation-unit parameter";
}

// Sec 6.20.4: in the compilation-unit scope, "parameter" is a synonym for "localparam".
TEST_F(ClassTest53Test, UnitParametersNAndM) {
  ASSERT_NE(m_unit, nullptr);
  const std::pair<std::string_view, std::string_view> expected[] = {{"N", "1"}, {"M", "2"}};
  for (const std::pair<std::string_view, std::string_view> &entry : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(entry.first, m_unit->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << entry.first << "' not found in the compilation unit";
    EXPECT_TRUE(parameter->getLocalParam()) << "Sec 6.20.4: '" << entry.first << "' is a local parameter";
    const hldb::Typespec *const type = hldb::getTypespec(parameter);
    ASSERT_NE(type, nullptr);
    EXPECT_EQ(type->getAnyType(), hldb::AnyType::IntTypespec) << "'" << entry.first << "' is declared int";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr);
    EXPECT_EQ(value->getDecompile(), entry.second);
  }
}

TEST_F(ClassTest53Test, CompilesWithoutErrors) {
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
