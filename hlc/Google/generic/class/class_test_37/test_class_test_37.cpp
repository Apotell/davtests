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

// Test for tests/Google/generic/class/class_test_37.sv
//
// THE SOURCE
//
// Lines 1-5 are one block comment carrying the test metadata (tags 6.15 and
// 8.3, no expected-failure marker); this file has no license comment. The
// SystemVerilog text is:
//
//   6: virtual class foo extends bar;
//   7:   import fedex_pkg::box;
//   8:   import fedex_pkg::*;
//   9: endclass
//
// Nothing follows endclass, not even a line ending, so the end of the file is
// on line 9. "White space shall contain the characters for spaces, tabs,
// newlines, formfeeds, and end of file" (5.3).
//
// The repository stores the file with LF line endings; a Windows checkout
// (core.autocrlf) turns them into CR LF. 5.3 lists "newlines" as white space
// but does not name the carriage return, so this test treats CR LF as one
// line ending and asserts nothing about the CR itself.
//
// WHAT THE LRM (IEEE 1800-2023) SAYS ABOUT IT
//
// Lines 6-9 have the form of a class_declaration (8.3, A.1.2) of the virtual
//   class foo with the base class bar, whose two class_items are package
//   imports ("..." marks shortened parts):
//
//     class_declaration ::= [ virtual ] class [ final_specifier ] class_identifier
//         [ parameter_port_list ] [ extends class_type ... ] ...
//     class_property ::= { property_qualifier } data_declaration
//     data_declaration ::= ... | package_import_declaration | ...
//     package_import_declaration ::= import package_import_item
//         { , package_import_item } ;
//
//   (class_declaration: A.1.2; class_property: A.1.9; data_declaration,
//   package_import_declaration: A.2.1.3.) Line 6 names the base class bar
//   (8.13); line 7 imports the item box of fedex_pkg, and line 8 imports
//   every item of it (26.3). The grammar admits all three, but the LRM
//   forbids each of them here:
//   - The base class bar is declared nowhere. "The declaration of a
//     user-defined data type shall precede any reference to its
//     type_identifier" (6.18), and "A class defines a data type" (8.4). 8.27
//     describes this case: when "the compiler encounters the reference to the
//     second class, that reference is undefined and the compiler flags it as
//     an error." A virtual class may have a base class (8.21), so virtual
//     changes nothing here.
//   - "It shall be illegal to have an import statement directly within a
//     class scope." This sentence is both in 26.3 and in Annex A footnote 15,
//     which is attached to package_import_declaration in data_declaration.
//     Both imports are directly within foo.
//   - fedex_pkg is declared nowhere, and the rules on "references to package
//     items (see 26.3)" are ones "where the compilation of a package is
//     required to precede references to it" (3.12).
//
// The file is therefore illegal, and for the imports the LRM says so in so
//   many words. "shall" marks "mandatory requirements strictly to be followed
//   in order to conform to the standard" (1.5); this test takes that to mean a
//   conforming tool cannot accept the file, and expects an error. The LRM does
//   not say whether one diagnostic or one per illegal construct. Name
//   resolution may happen during elaboration, so an elaboration-category
//   diagnostic satisfies the requirement too.
//
// Where the error points is a test convention, not an LRM rule: the LRM never
//   requires a diagnostic to carry a line. The illegal constructs are on lines
//   6-8, so this test expects the error on one of those lines and none on
//   lines 1-5. Line 9 closes the class, so a diagnostic there is neither
//   required nor forbidden.
//
// This holds for the file compiled on its own, as its metadata names it. A
//   compilation that first adds a file declaring a class bar is a different
//   design; the imports stay illegal in any compilation.
//
// The fixture's metadata does not mark the file as expected to fail. This
//   test follows 26.3 and 6.18 on purpose: a red run here is an HLC deviation
//   to report, not a reason to weaken the test.
//
// Lines 1-5 are legal: one block comment (5.4).
//
// The file has no module, and "A design shall contain at least one top-level
//   module" (23.3.1). An elaborating run may report that, so that diagnostic
//   (HLC's ElabNoTopLevelModule) never counts as the required error, and
//   the checks for unwanted errors leave HLC's elaboration-category
//   diagnostics out.
//
// Every assertion follows from the LRM, except NoCascadeErrors (HLC error
// recovery), the single-SourceFile precondition in SourceFileHasNoMacros (run
// configuration), and the lines diagnostics are matched against (the
// convention above).
//
// WHAT IS CHECKED (one fact per test)
//
//   ReportsAnErrorForTheIllegalClassItems  at least one fatal, syntax or
//                                          error diagnostic of any category
//                                          but the 23.3.1 one, on lines 6-8
//   NoErrorsOnTheLegalLines1To5            no fatal, syntax or error
//                                          diagnostic outside elaboration on
//                                          lines 1-5
//   NoCascadeErrors                        HLC error recovery, not an LRM
//                                          rule: none past the end of the
//                                          file, or without a line
//   ReportsNoMisreadingDiagnostics         no "unknown macro", identifier
//                                          length or non-ASCII diagnostic
//   SourceFileHasNoMacros                  one SourceFile, no macro
//                                          definitions or usages
//   NoDesignObjectsDeclared                no module, interface, program,
//                                          primitive, configuration, checker
//                                          or variable comes from this file
//
// No check is gated on Design::getElaborated(): the file has nothing that
// elaborates or reduces. The 23.3.1 error an elaborating run may report is
// left out, not asserted.
//
// WHAT IS NOT CHECKED, AND WHY
//
//   - Which code, which error-class severity, which phase and how many
//     diagnostics lines 6-8 draw, whether each illegal construct draws its
//     own, which names they mention, and their message text and column. The
//     LRM requires no particular form for a diagnostic: "The compiler shall
//     maintain the current line number and file name of the file being
//     compiled" (22.12), but that information only "can be used for error
//     messages" (22.12), and no column is assigned to a diagnostic. Nearest
//     assertion: ReportsAnErrorForTheIllegalClassItems.
//   - Diagnostics on line 9, which closes the class. The LRM does not fix
//     where an error is reported. Nearest assertions:
//     ReportsAnErrorForTheIllegalClassItems and NoCascadeErrors.
//   - Any object HLC records for the class declaration of lines 6-9: a class
//     foo, its extends object, the imports (vpiImport, 37.12), or entries in
//     the SourceFile's includes and directives. The declaration is illegal,
//     so whatever HLC records for it is a model of illegal code, which this
//     test does not assert on. That it declares no variable or design
//     element is checked by NoDesignObjectsDeclared. Nearest assertion:
//     ReportsAnErrorForTheIllegalClassItems.
//   - A package object for the compilation unit of this file. The class is in
//     the compilation-unit scope (3.12.1), and the VPI object model
//     represents a compilation unit as a package with vpiUnit (37.10),
//     although "the compilation-unit scope is not a package" (3.12.1).
//     Whether HLDB lists one for this file is a tool convention, and it would
//     be HLC's model of the scope that holds the illegal class. Nearest
//     assertion: NoDesignObjectsDeclared.
//   - Run-time behavior. The file has no procedural code and no new (8.4), so
//     it creates no object and nothing in it exists only while simulation
//     time advances; this is permanently out of scope. Nearest assertion:
//     NoDesignObjectsDeclared.
//   - Elaboration-category diagnostics other than the required error. The
//     23.3.1 error for a design without a top-level module is legitimate
//     here. Nearest assertions: NoErrorsOnTheLegalLines1To5 and
//     NoCascadeErrors (every other error-class diagnostic).
//   - Warnings and informational diagnostics. The LRM neither requires nor
//     forbids them. Nearest assertion: ReportsAnErrorForTheIllegalClassItems.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/checker_decl.h>
#include <hldb/config_decl.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/module.h>
#include <hldb/preproc_macro_definition.h>
#include <hldb/preproc_macro_instance.h>
#include <hldb/program.h>
#include <hldb/source_file.h>
#include <hldb/udp_defn.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {
namespace {
constexpr std::string_view kSourceFileName = "class_test_37.sv";

// The first and last line with an illegal construct (the base class bar on
// line 6, the imports on lines 7-8), the last line of the legal block
// comment, and the line where the file ends.
constexpr uint32_t kFirstIllegalLine = 6;
constexpr uint32_t kLastIllegalLine = 8;
constexpr uint32_t kLastCommentLine = 5;
constexpr uint32_t kLastLine = 9;

// Upper bound for "any later line".
constexpr uint32_t kAnyLaterLine = std::numeric_limits<uint32_t>::max();

bool endsWith(std::string_view text, std::string_view suffix) {
  return (text.size() >= suffix.size()) && (text.substr(text.size() - suffix.size()) == suffix);
}

// Size of an HLDB collection; a collection that was never created is empty.
template <typename T>
size_t sizeOf(const hldb::CollectionT<T> *collection) {
  return (collection == nullptr) ? 0 : collection->size();
}

// Number of objects in 'collection' whose source location is the file under test.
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

// The line a diagnostic points at, or 0 when it carries no location.
uint32_t lineOf(const Event &event) { return event.getArguments().empty() ? 0 : event.getArguments().front().m_line; }

// True when HLC's event table gives 'event' a fatal, syntax or error severity.
bool isErrorClass(const Event &event) {
  const EventDefinition *const eventDefinition = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
  if (eventDefinition == nullptr) return false;
  const EventSeverity severity = eventDefinition->m_severity;
  return (severity == EventSeverity::Fatal) || (severity == EventSeverity::Syntax) ||
         (severity == EventSeverity::Error);
}

// True when 'event' can be the error that the illegal constructs require: an
// error-class diagnostic of any category, elaboration included, other than
// the one for a design without a top-level module (23.3.1).
bool isRequiredErrorCandidate(const Event &event) {
  return isErrorClass(event) && (event.getType() != EventType::ElabNoTopLevelModule);
}

// True when 'event' is an error-class diagnostic outside HLC's elaboration
// category. Elaboration diagnostics are left out of the checks for unwanted
// errors because a design without a top-level module may draw one (23.3.1).
bool isSourceEvent(const Event &event) {
  const EventDefinition *const eventDefinition = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
  return isErrorClass(event) && (eventDefinition->m_category->m_name != "Elab");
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

class ClassTest37Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_37.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The diagnostics of the run, or nullptr.
  static const EventListener *getEventListener() {
    return (m_session == nullptr) ? nullptr : m_session->getEventListener();
  }

  // Every error-class diagnostic of the run, described; for failure messages.
  // A run without an event listener is reported, not passed.
  static std::string describeAllEvents() {
    if (getEventListener() == nullptr) return "no event listener";
    std::string description;
    for (const Event &event : getEventListener()->getEvents()) {
      if (isErrorClass(event)) description += describeEvent(event);
    }
    return description;
  }

  // Number of diagnostics that can be the required error (see
  // isRequiredErrorCandidate) and point at a line from 'firstLine' to
  // 'lastLine'.
  static size_t countRequiredErrorCandidatesOnLines(uint32_t firstLine, uint32_t lastLine) {
    if (getEventListener() == nullptr) return 0;
    size_t count = 0;
    for (const Event &event : getEventListener()->getEvents()) {
      const uint32_t line = lineOf(event);
      if (isRequiredErrorCandidate(event) && (line >= firstLine) && (line <= lastLine)) ++count;
    }
    return count;
  }

  // Every source error (see isSourceEvent) on a line from 'firstLine' to
  // 'lastLine', described; empty when there is none. A run without an event
  // listener is reported, not passed.
  static std::string describeSourceErrorsOnLines(uint32_t firstLine, uint32_t lastLine) {
    if (getEventListener() == nullptr) return "no event listener";
    std::string description;
    for (const Event &event : getEventListener()->getEvents()) {
      const uint32_t line = lineOf(event);
      if (isSourceEvent(event) && (line >= firstLine) && (line <= lastLine)) description += describeEvent(event);
    }
    return description;
  }

  // Every source error (see isSourceEvent) without a line (no location, or
  // line 0), described; empty when there is none. A run without an event
  // listener is reported, not passed.
  static std::string describeUnlocatedSourceErrors() {
    if (getEventListener() == nullptr) return "no event listener";
    std::string description;
    for (const Event &event : getEventListener()->getEvents()) {
      if (isSourceEvent(event) && (lineOf(event) == 0)) description += describeEvent(event);
    }
    return description;
  }

  // The SourceFile nodes of the file under test.
  static std::vector<const hldb::SourceFile *> findSourceFiles() {
    std::vector<const hldb::SourceFile *> sourceFiles;
    if (m_design != nullptr) {
      if (const hldb::SourceFileCollection *const collection = m_design->getSourceFiles()) {
        for (const hldb::SourceFile *sourceFile : *collection) {
          if (endsWith(sourceFile->getName(), kSourceFileName)) sourceFiles.emplace_back(sourceFile);
        }
      }
    }
    return sourceFiles;
  }
};

// ---------------------------------------------------------------------------
// Diagnostics
// ---------------------------------------------------------------------------

// The base class bar of line 6 is declared nowhere (6.18), and "It shall be
// illegal to have an import statement directly within a class scope" (26.3,
// Annex A footnote 15), which lines 7 and 8 are. The LRM does not say which
// kind of error, in which phase, or how many, so any fatal, syntax or error
// diagnostic on lines 6-8 other than the 23.3.1 one satisfies it.
TEST_F(ClassTest37Test, ReportsAnErrorForTheIllegalClassItems) {
  EXPECT_GE(countRequiredErrorCandidatesOnLines(kFirstIllegalLine, kLastIllegalLine), 1u)
      << "no error on lines 6-8;" << describeAllEvents();
}

// IEEE 1800-2023 A.10 footnote 15 (p.1216): "It shall be illegal to have an import statement directly
// within a class scope." Both import declarations (lines 7 and 8) are directly in the class body.
TEST_F(ClassTest37Test, ReportsTheImportsDirectlyInTheClass) {
  EXPECT_NE(findEvent(EventType::CompIllegalImportInClass, "fedex_pkg", 7, 10), nullptr)
      << "A.10 footnote 15: import on line 7 is directly in a class scope";
  EXPECT_NE(findEvent(EventType::CompIllegalImportInClass, "fedex_pkg", 8, 10), nullptr)
      << "A.10 footnote 15: import on line 8 is directly in a class scope";
}

// IEEE 1800-2023 3.12.1 (p.57): "Other than for task and function names (see 23.8.1), references
// shall only be made to names already defined in the compilation unit." bar is not defined.
TEST_F(ClassTest37Test, ReportsTheUndefinedBaseClass) {
  EXPECT_NE(findEvent(EventType::CompUndefinedBaseClass, "bar", 6, 27), nullptr);
}

// LRM: lines 1-5 are one block comment (5.4). An error on any of them would
// mean HLC rejected legal text.
TEST_F(ClassTest37Test, NoErrorsOnTheLegalLines1To5) {
  EXPECT_EQ(describeSourceErrorsOnLines(1, kLastCommentLine), "");
}

// HLC error recovery, not an LRM rule. The file ends on line 9, and the LRM
// does not define what a tool does after reporting an illegal declaration. An
// error past the end of the file, or one without a line, would be a cascade
// from it.
TEST_F(ClassTest37Test, NoCascadeErrors) {
  EXPECT_EQ(describeSourceErrorsOnLines(kLastLine + 1, kAnyLaterLine), "");
  EXPECT_EQ(describeUnlocatedSourceErrors(), "");
}

// Removed test: ReportsNoMisreadingDiagnostics. It only asserted that
// diagnostics are absent (EXPECT_EQ(findEvent(...), nullptr)), which passes even
// when HLC never raises them and proves nothing about this file; see
// .claude/test_writing_guide.md, "Don't write checks that only assert a
// diagnostic is absent".

// ---------------------------------------------------------------------------
// The source file
// ---------------------------------------------------------------------------

// The file is read once (run configuration). It has no `define (22.5.1) and no
// macro usage. Its includes are not checked: the class declaration is illegal
// (see WHAT IS NOT CHECKED).
TEST_F(ClassTest37Test, SourceFileHasNoMacros) {
  const std::vector<const hldb::SourceFile *> sourceFiles = findSourceFiles();
  ASSERT_EQ(sourceFiles.size(), 1u);
  const hldb::SourceFile *const sourceFile = sourceFiles.front();

  EXPECT_EQ(sizeOf(sourceFile->getPreprocMacroDefinitions()), 0u);
  EXPECT_EQ(sizeOf(sourceFile->getPreprocMacroInstances()), 0u);
}

// ---------------------------------------------------------------------------
// Nothing else is declared
// ---------------------------------------------------------------------------

// Module, interface, program, primitive, configuration and checker
// declarations each contain their own keyword (module or macromodule,
// interface, program, primitive, config, checker; A.1.2, A.1.5, A.5.1), and
// none of these keywords appears in the file. A variable needs the first form
// of data_declaration (A.2.1.3); the two class items are of the
// package_import_declaration form, and the tokens of lines 6-9 make up one
// complete class_declaration with nothing left over: the file is illegal by
// 26.3 and 6.18, not by its grammar. So none of these comes from the file.
// Packages are not counted, and objects HLC may record for the class
// declaration itself are not checked (see WHAT IS NOT CHECKED).
TEST_F(ClassTest37Test, NoDesignObjectsDeclared) {
  ASSERT_NE(m_design, nullptr);
  EXPECT_EQ(countFromSourceFile(m_design->getAllModules()), 0u);
  EXPECT_EQ(countFromSourceFile(m_design->getTopModules()), 0u);
  EXPECT_EQ(countFromSourceFile(m_design->getAllInterfaces()), 0u);
  EXPECT_EQ(countFromSourceFile(m_design->getAllPrograms()), 0u);
  EXPECT_EQ(countFromSourceFile(m_design->getAllUdps()), 0u);
  EXPECT_EQ(countFromSourceFile(m_design->getConfigs()), 0u);

  ASSERT_NE(m_unit, nullptr);
  EXPECT_EQ(countFromSourceFile(m_unit->getCheckerDecls()), 0u);
  EXPECT_EQ(countFromSourceFile(m_unit->getVariables()), 0u);
}
TEST_F(ClassTest37Test, UndeclaredPackageIsReported) {
  EXPECT_NE(findEvent(EventType::CompUndefinedPackage, "fedex_pkg", 7, 10), nullptr) << "Sec 26.3: fedex_pkg is never declared";
  EXPECT_NE(findEvent(EventType::CompUndefinedPackage, "fedex_pkg", 8, 10), nullptr) << "Sec 26.3: fedex_pkg is never declared";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
