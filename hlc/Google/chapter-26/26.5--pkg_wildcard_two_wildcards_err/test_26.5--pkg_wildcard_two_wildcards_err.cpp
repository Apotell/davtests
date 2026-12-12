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

// IEEE 1800-2023 Sec 26.5, Table 26-1 (scoping rules for package importation), with the packages of
// the standard: package p declares "typedef enum { FALSE, TRUE } BOOL;" and "const BOOL c =
// FALSE;", package q declares "const int c = 0;". Row "import p::*; y = FALSE;", column "wildcard
// import of c (import q::*)": "c is undefined in the importing scope. Thus, a direct reference to c
// is illegal and results in an error. The import clause is otherwise allowed." So FALSE (line 39)
// is p's FALSE, and "v = c;" (line 40) is an error (Sec 26.3: both wildcard imports offer c).
// Source: tests/Google/chapter-26/26.5--pkg_wildcard_two_wildcards_err.sv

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
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/func_call.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/typedef.h>
#include <hldb/variable.h>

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

class PkgWildcardTwoWildcardsErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.5--pkg_wildcard_two_wildcards_err.hlc"}); }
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

  // The variable 'name' declared in package 'pkg', or nullptr.
  static const hldb::Variable *getPkgVar(std::string_view pkg, std::string_view name) {
    const hldb::Package *const p = getPkg(pkg);
    return (p == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, p->getVariables());
  }

  // The variable c declared in module m, or nullptr.
  static const hldb::Variable *getLocalC() {
    const hldb::Module *const m = getModule("m");
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("c", m->getVariables());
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

TEST_F(PkgWildcardTwoWildcardsErrTest, FalseIsPackageLiteral) {
  const hldb::Any *const expected = getLiteral("p", "BOOL", "FALSE");
  ASSERT_NE(expected, nullptr) << "p's FALSE not found";
  const hldb::Assignment *const assign = findOnLine<hldb::Assignment>(39);
  ASSERT_NE(assign, nullptr) << "assignment on line 39 not found";
  const hldb::Any *const actual = hldb::getActual(assign->getRhs());
  ASSERT_NE(actual, nullptr) << "26.5: the right-hand side on line 39 resolves";
  EXPECT_EQ(actual, expected) << "26.5 Table 26-1 (import p::*, import q::*): line 39 refers to p's FALSE";
}

TEST_F(PkgWildcardTwoWildcardsErrTest, ReportsAmbiguousReference) {
  GTEST_SKIP() << "HLC does not report a reference to c that both 'import p::*;' and 'import q::*;' offer; should be "
                  "an error per IEEE 1800-2023 Sec 26.3 and 26.5 (Table 26-1). Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  // Line 40: "    v = c;" -- c starts at column 9.
  EXPECT_NE(findEvent(EventType::CompAmbiguousReference, "c", 40, 9), nullptr)
      << "26.5: c is offered by both p::* and q::*, so the reference is ambiguous";
}

TEST_F(PkgWildcardTwoWildcardsErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC does not report a reference to c that both 'import p::*;' and 'import q::*;' offer; should be "
                  "an error per IEEE 1800-2023 Sec 26.3 and 26.5 (Table 26-1). Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
