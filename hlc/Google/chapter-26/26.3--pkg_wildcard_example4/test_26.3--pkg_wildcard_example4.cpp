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

// IEEE 1800-2023 Sec 26.3, Example 4: "There are two wildcard imports, but only the wildcard import
// p::* that is lexically preceding the occurrence of f() is considered. In this case, f binds to
// p::f." Here the call is on line 39, "import p::*;" on line 36 and "import p2::*;" on line 41.
// Source: tests/Google/chapter-26/26.3--pkg_wildcard_example4.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/ref_obj.h>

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

class PkgWildcardExample4Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--pkg_wildcard_example4.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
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
};

TEST_F(PkgWildcardExample4Test, CallBindsToPF) {
  const hldb::Package *const scope = getPkg("p");
  ASSERT_NE(scope, nullptr) << "package p not found";
  const hldb::Function *const expected = hldb::findByName<hldb::Function>("f", scope->getTaskFuncs());
  ASSERT_NE(expected, nullptr) << "p's function f not found";
  const hldb::FuncCall *const call = findOnLine<hldb::FuncCall>(39);
  ASSERT_NE(call, nullptr) << "call f() on line 39 not found";
  ASSERT_NE(call->getTaskFunc(), nullptr) << "26.3: f() on line 39 resolves";
  EXPECT_EQ(call->getTaskFunc(), expected) << "26.3: f() on line 39 binds to p's f";

  // Sec 26.3, 37.12 detail 4: the call, in block b, imports f into top through top's 'import p::*;';
  // nothing is imported through 'import p2::*;'.
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr) << "module top not found";
  ASSERT_NE(top->getPackageImports(), nullptr);
  const hldb::PackageImport *fromP = nullptr;
  const hldb::PackageImport *fromP2 = nullptr;
  for (const hldb::PackageImport *const import : *top->getPackageImports()) {
    if (import->getName() == "p") fromP = import;
    if (import->getName() == "p2") fromP2 = import;
  }
  ASSERT_NE(fromP, nullptr) << "'import p::*;' not found";
  ASSERT_NE(fromP->getImportedItems(), nullptr) << "26.3: the call imports f through 'import p::*;'";
  ASSERT_EQ(fromP->getImportedItems()->size(), 1u);
  EXPECT_EQ(fromP->getImportedItems()->at(0), expected) << "26.3: 'import p::*;' imports p's f";
  ASSERT_NE(fromP2, nullptr) << "'import p2::*;' not found";
  EXPECT_TRUE((fromP2->getImportedItems() == nullptr) || fromP2->getImportedItems()->empty())
      << "26.3: 'import p2::*;' comes after the call and imports nothing";
}

TEST_F(PkgWildcardExample4Test, NoErrors) {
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
