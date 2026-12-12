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

// Test for
// tests/Google/chapter-23/chapter-23_testsuit-1/23.2.1--header-package-import.sv
//
// THE SOURCE
//
//   21: package p;
//   22:   parameter int W = 8;
//   23: endpackage
//
//   25: module m;
//   26:   import p::*;
//   27:   localparam int W2 = W;
//   28: endmodule
//
// WHAT THE LRM (IEEE 1800-2023) SAYS ABOUT IT
//
// "The module header defines the following: ... A package import list of
// the module" (23.2.1), and module_nonansi_header / module_ansi_header both
// place { package_import_declaration } before the parameter port list
// (Syntax 23-1). "import p::*;" makes every member of package p, here
// parameter W, visible inside module m, so localparam W2's constant
// expression can reference W directly without a p:: prefix.
//
// WHAT IS CHECKED (one fact per test, in source order)
//
//   CompilesWithoutErrors      no fatal, syntax or error diagnostic
//   BothAreAccepted            no such diagnostic on lines 21-28
//   PackagePIsDeclared         exactly one package from this file, named p,
//                              with parameter W
//   ModuleMIsDeclared          exactly one module from this file, named m
//   ModuleHeaderCarriesImportOfP   the module carries a wildcard
//                              PackageImport naming package p (23.2.1's
//                              "package import list of the module")
//   LocalparamW2ResolvesThroughTheImport   W2's vpiExpr (37.28 detail 3)
//                              resolves W to the very Parameter object
//                              declared inside package p, proving the
//                              import made it visible
//
// WHAT IS NOT CHECKED, AND WHY
//
//   - The numeric value of W2 (8). Evaluating a resolved constant
//     expression is a different concern (Clause 11) from the module
//     header's import mechanism (23.2.1) that this file targets; the
//     identity check on the resolved Parameter is the stronger and more
//     directly relevant assertion.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {
namespace {
constexpr std::string_view kSourceFileName = "23.2.1--header-package-import.sv";
constexpr uint32_t kFirstLine = 21;
constexpr uint32_t kLastLine = 28;

bool endsWith(std::string_view text, std::string_view suffix) {
  return (text.size() >= suffix.size()) && (text.substr(text.size() - suffix.size()) == suffix);
}

template <typename T>
size_t countFromSourceFile(const hldb::CollectionT<T> *collection) {
  size_t count = 0;
  if (collection != nullptr) {
    for (const T *object : *collection) {
      if (endsWith(object->getFile(), kSourceFileName)) ++count;
    }
  }
  return count;
}

template <typename T>
const T *findFromSourceFile(const hldb::CollectionT<T> *collection) {
  if (collection != nullptr) {
    for (const T *object : *collection) {
      if (endsWith(object->getFile(), kSourceFileName)) return object;
    }
  }
  return nullptr;
}

uint32_t lineOf(const Event &event) { return event.getArguments().empty() ? 0 : event.getArguments().front().m_line; }

// True for an error-class event: fatal, syntax or error severity.
bool isErrorClass(const Event &event) {
  const EventDefinition *const eventDefinition = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
  if (eventDefinition == nullptr) return false;
  const EventSeverity severity = eventDefinition->m_severity;
  return (severity == EventSeverity::Fatal) || (severity == EventSeverity::Syntax) ||
         (severity == EventSeverity::Error);
}

// One event as hldb::renderEvent() prints it, one line per output line, so that a
// failing test shows what was reported and where.
std::string describeEvent(const Event &event) {
  std::ostringstream oss;
  const std::vector<std::string> lines = hldb::renderEvent(event);
  std::copy(lines.cbegin(), lines.cend(), std::ostream_iterator<std::string>(oss, "\n"));
  return oss.str();
}
}  // namespace

class HeaderPackageImportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "header_package_import.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static std::string eventsOnLines(uint32_t firstLine, uint32_t lastLine) {
    hlc::EventListener *const listener = m_session->getEventListener();
    std::ostringstream oss;
    for (const Event &event : listener->getEvents()) {
      const uint32_t line = lineOf(event);
      if (isErrorClass(event) && (line >= firstLine) && (line <= lastLine)) oss << describeEvent(event);
    }
    return oss.str();
  }

  static std::string allEvents() { return eventsOnLines(0, std::numeric_limits<uint32_t>::max()); }

  static const hldb::Package *findPackage() {
    return (m_design == nullptr) ? nullptr : findFromSourceFile(m_design->getAllPackages());
  }
  static const hldb::Module *findModule() {
    return (m_design == nullptr) ? nullptr : findFromSourceFile(m_design->getAllModules());
  }
};

TEST_F(HeaderPackageImportTest, CompilesWithoutErrors) { EXPECT_EQ(allEvents(), ""); }

TEST_F(HeaderPackageImportTest, BothAreAccepted) { EXPECT_EQ(eventsOnLines(kFirstLine, kLastLine), ""); }

TEST_F(HeaderPackageImportTest, PackagePIsDeclared) {
  ASSERT_NE(m_design, nullptr);
  EXPECT_EQ(countFromSourceFile(m_design->getAllPackages()), 1u);

  const hldb::Package *const package = findPackage();
  ASSERT_NE(package, nullptr);
  EXPECT_EQ(package->getDefName(), std::string_view("p"));
  EXPECT_NE(hldb::findByName<hldb::Parameter>("W", package->getParameters()), nullptr);
}

TEST_F(HeaderPackageImportTest, ModuleMIsDeclared) {
  ASSERT_NE(m_design, nullptr);
  EXPECT_EQ(countFromSourceFile(m_design->getAllModules()), 1u);

  const hldb::Module *const module = findModule();
  ASSERT_NE(module, nullptr);
  EXPECT_EQ(module->getDefName(), std::string_view("m"));
}

TEST_F(HeaderPackageImportTest, ModuleHeaderCarriesImportOfP) {
  ASSERT_NE(m_design, nullptr);
  const hldb::Module *const module = findModule();
  ASSERT_NE(module, nullptr);

  // HLDB records each package_import_item of an import declaration as a
  // PackageImport on the scope it is written in, named after the package
  // imported from; "*" is the item of a wildcard import (26.3).
  const hldb::PackageImport *const packageImport =
      hldb::findByName<hldb::PackageImport>("p", module->getPackageImports());
  ASSERT_NE(packageImport, nullptr);
  EXPECT_EQ(packageImport->getItem(), std::string_view("*"));
}

TEST_F(HeaderPackageImportTest, LocalparamW2ResolvesThroughTheImport) {
  const hldb::Package *const package = findPackage();
  const hldb::Module *const module = findModule();
  ASSERT_NE(package, nullptr);
  ASSERT_NE(module, nullptr);

  const hldb::Parameter *const packageW = hldb::findByName<hldb::Parameter>("W", package->getParameters());
  ASSERT_NE(packageW, nullptr);

  const hldb::Parameter *const w2Assign = hldb::findByName<hldb::Parameter>("W2", module->getParameters());
  ASSERT_NE(w2Assign, nullptr);

  const hldb::RefObj *const rhs = w2Assign->getExpr<hldb::RefObj>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getName(), std::string_view("W"));

  const hldb::Parameter *const resolved = rhs->getActual<hldb::Parameter>();
  ASSERT_NE(resolved, nullptr);
  EXPECT_EQ(resolved, packageW) << "W2's initializer did not resolve to package p's own parameter W";
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
