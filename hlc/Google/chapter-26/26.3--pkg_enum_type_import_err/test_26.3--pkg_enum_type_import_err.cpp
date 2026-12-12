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

// IEEE 1800-2023 Sec 26.3, the example module top1: "the import of the enumeration type teeth_t does not
// import the enumeration literals ORIGINAL and FALSE." So q::FALSE on line 39 is q's literal, while
// the unqualified FALSE on line 40 "refers to the FALSE enumeration literal imported from p", whose
// type bool_t cannot be assigned to the teeth_t variable myteeth (Sec 6.19.3): an error.
// Module m: Sec 6.19.4 "A cast shall be required for an expression that is assigned to an enum variable
// where the type of the expression is not equivalent to the enumeration type of the variable", and an
// enum typedef matches only itself (Sec 6.22.1 d). So v = a (line 52, a variable of e1_t) and v = A
// (line 53, a literal of e1_t) are errors for the e2_t variable v; the cast e2_t'(A) (line 54) is legal,
// and so is w = A (line 55): e3_t is a typedef renaming e1_t, the same type (Sec 6.22.1 b).
// Source: tests/Google/chapter-26/26.3--pkg_enum_type_import_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/enum.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/func_call.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

// Collects the assignments, function calls and references of the design.
class LineCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::Any *> m_objects;

 protected:
  void visitAssignment(const hldb::Assignment *object) override { m_objects.emplace_back(object); }
  void visitFuncCall(const hldb::FuncCall *object) override { m_objects.emplace_back(object); }
  void visitRefObj(const hldb::RefObj *object) override { m_objects.emplace_back(object); }
};

class PkgEnumTypeImportErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--pkg_enum_type_import_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The literal 'literal' of the enum typedef 'type' declared in package 'pkg', or nullptr.
  static const hldb::EnumConst *getLiteral(std::string_view pkg, std::string_view type, std::string_view literal) {
    const hldb::Package *const p = getPkg(pkg);
    if (p == nullptr) return nullptr;
    const hldb::Typedef *const td = hldb::findByName<hldb::Typedef>(type, p->getTypedefs());
    if (td == nullptr) return nullptr;
    const hldb::EnumTypespec *const ets = hldb::getActual<hldb::EnumTypespec>(td->getAlias());
    if ((ets == nullptr) || (ets->getEnum() == nullptr)) return nullptr;
    return hldb::findByName<hldb::EnumConst>(literal, ets->getEnum()->getEnumConsts());
  }

  // The first object of class T that starts on 'line' (any column), or nullptr.
  template <typename T>
  static const T *findOnLine(uint32_t line) {
    LineCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      if (object->getStartLine() != line) continue;
      if (const T *const t = any_cast<T>(object)) return t;
    }
    return nullptr;
  }

  // The reference named 'name' that starts on 'line', or nullptr.
  static const hldb::RefObj *findRef(std::string_view name, uint32_t line) {
    LineCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      if (object->getStartLine() != line) continue;
      const hldb::RefObj *const ref = any_cast<hldb::RefObj>(object);
      if ((ref != nullptr) && (ref->getName() == name)) return ref;
    }
    return nullptr;
  }

  // True if an error-or-worse event (syntax and fatal included) has an argument on 'line'.
  static bool hasErrorOnLine(uint32_t line) {
    for (const hldb::Event &e : m_session->getEventListener()->getEvents()) {
      const hldb::EventDefinition *const def = e.getDefinition();
      if ((def == nullptr) || (def->m_severity > hldb::EventSeverity::Error)) continue;
      for (const hldb::EventArg &arg : e.getArguments()) {
        if (arg.m_line == line) return true;
      }
    }
    return false;
  }
};

TEST_F(PkgEnumTypeImportErrTest, MyteethIsOfTypeTeethT) {
  const hldb::Package *const pkg = getPkg("q");
  ASSERT_NE(pkg, nullptr);
  const hldb::Typedef *const expected = hldb::findByName<hldb::Typedef>("teeth_t", pkg->getTypedefs());
  ASSERT_NE(expected, nullptr) << "typedef teeth_t not found in q";
  const hldb::Module *const scope = getModule("top1");
  ASSERT_NE(scope, nullptr) << "module top1 not found";
  for (std::string_view name : {"myteeth"}) {
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, scope->getVariables());
    ASSERT_NE(v, nullptr) << "variable " << name << " not found";
    ASSERT_NE(v->getTypespec(), nullptr) << "variable " << name << " has a type";
    const hldb::TypedefTypespec *const tts = v->getTypespec()->getActual<hldb::TypedefTypespec>();
    ASSERT_NE(tts, nullptr) << "26.3: the type of " << name << " resolves to a typedef";
    EXPECT_EQ(tts->getTypedef(), expected) << "26.3: " << name << " is of type q::teeth_t";
  }
}

TEST_F(PkgEnumTypeImportErrTest, QualifiedFalseBindsToQLiteral) {
  const hldb::EnumConst *const expected = getLiteral("q", "teeth_t", "FALSE");
  ASSERT_NE(expected, nullptr) << "literal FALSE of q::teeth_t not found";
  const hldb::Assignment *const assign = findOnLine<hldb::Assignment>(39);
  ASSERT_NE(assign, nullptr) << "assignment on line 39 not found";
  const hldb::Any *const actual = hldb::getActual(assign->getRhs());
  ASSERT_NE(actual, nullptr) << "26.3: the right-hand side on line 39 resolves";
  EXPECT_EQ(actual, expected) << "26.3: the right-hand side on line 39 is q's FALSE";
}

TEST_F(PkgEnumTypeImportErrTest, UnqualifiedFalseBindsToPLiteral) {
  const hldb::EnumConst *const expected = getLiteral("p", "bool_t", "FALSE");
  ASSERT_NE(expected, nullptr) << "literal FALSE of p::bool_t not found";
  const hldb::Assignment *const assign = findOnLine<hldb::Assignment>(40);
  ASSERT_NE(assign, nullptr) << "assignment on line 40 not found";
  const hldb::Any *const actual = hldb::getActual(assign->getRhs());
  ASSERT_NE(actual, nullptr) << "26.3: the right-hand side on line 40 resolves";
  EXPECT_EQ(actual, expected) << "26.3: the right-hand side on line 40 is p's FALSE";
}

TEST_F(PkgEnumTypeImportErrTest, ReportsErrorOnLine40) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(40)) << "26.3: FALSE is p's bool_t literal and cannot be assigned to a teeth_t";
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "myteeth", 40, 5), nullptr)
      << "6.19.4: a value of type bool_t assigned to the teeth_t variable myteeth needs a cast";
}

TEST_F(PkgEnumTypeImportErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

TEST_F(PkgEnumTypeImportErrTest, OtherEnumVariableAndLiteralNeedACast) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "v", 52, 5), nullptr)
      << "6.19.4: the e1_t variable a assigned to the e2_t variable v needs a cast";
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "v", 53, 5), nullptr)
      << "6.19.4: the e1_t literal A assigned to the e2_t variable v needs a cast";
}

TEST_F(PkgEnumTypeImportErrTest, CastToTheEnumTypeIsTheRightHandSide) {
  const hldb::Assignment *const assign = findOnLine<hldb::Assignment>(54);
  ASSERT_NE(assign, nullptr) << "assignment on line 54 not found";
  const hldb::Operation *const cast = assign->getRhs<hldb::Operation>();
  ASSERT_NE(cast, nullptr) << "6.19.4: the right-hand side on line 54 is the cast e2_t'(A)";
  EXPECT_EQ(cast->getOpType(), vpiCastOp);
}

TEST_F(PkgEnumTypeImportErrTest, RenamingTypedefIsTheSameEnum) {
  const hldb::Module *const scope = getModule("m");
  ASSERT_NE(scope, nullptr) << "module m not found";
  const hldb::Variable *const w = hldb::findByName<hldb::Variable>("w", scope->getVariables());
  ASSERT_NE(w, nullptr) << "variable w not found";
  const hldb::EnumTypespec *const wType = hldb::getTypedefTarget<hldb::EnumTypespec>(hldb::getTypespec(w));
  ASSERT_NE(wType, nullptr) << "6.22.1 b: the type of w, e3_t, renames the enum type e1_t";
  const hldb::Assignment *const assign = findOnLine<hldb::Assignment>(55);
  ASSERT_NE(assign, nullptr) << "assignment on line 55 not found";
  const hldb::EnumConst *const a = hldb::getActual<hldb::EnumConst>(assign->getRhs());
  ASSERT_NE(a, nullptr) << "the right-hand side on line 55 is the literal A";
  EXPECT_EQ(a->getName(), std::string_view("A"));
  ASSERT_NE(wType->getEnum(), nullptr);
  EXPECT_EQ(a->getParent(), wType->getEnum()) << "6.22.1 b: A is a literal of the enum type of w";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
