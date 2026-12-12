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

// Test for tests/Google/generic/class/class_test_24.sv
//
// THE SOURCE
//
// Lines 1-5 are one block comment carrying the test metadata (tags 6.15 and
// 8.3, no expected-failure marker); this file has no license comment. The
// SystemVerilog text is one line:
//
//   6: class Foo implements Bar, Blah, Baz; endclass
//
// Nothing follows endclass, not even a line ending, so the end of the file is
// on line 6. "White space shall contain the characters for spaces, tabs,
// newlines, formfeeds, and end of file" (5.3), so endclass ends there.
//
// The repository stores the file with LF line endings; a Windows checkout
// (core.autocrlf) turns them into CR LF. 5.3 lists "newlines" as white space
// but does not name the carriage return, so this test treats CR LF as one
// line ending and asserts nothing about the CR itself.
//
// WHAT THE LRM (IEEE 1800-2023) SAYS ABOUT IT
//
// Line 6 has the form of a class_declaration (8.3, A.1.2; A.2.2.1 for
//   interface_class_type) of the class Foo with the clause "implements Bar,
//   Blah, Baz" ("..." marks a shortened part):
//
//     class_declaration ::= [ virtual ] class [ final_specifier ] class_identifier
//         [ parameter_port_list ] [ extends class_type ... ]
//         [ implements interface_class_type { , interface_class_type } ] ;
//         { class_item } endclass [ : class_identifier ]
//     interface_class_type ::= ps_class_identifier [ parameter_value_assignment ]
//
//   Bar is the first interface_class_type, and ", Blah" and ", Baz" are two
//   rounds of the "{ , interface_class_type }" repetition. The grammar is
//   sound, but none of the three names it implements is declared anywhere:
//   - "A non-interface class can be declared as implementing one or more
//     interface classes" (8.26). A class "may implement, but not extend, one
//     or more interface classes" and "may not implement a class or virtual
//     class" (8.26.2), so Bar, Blah and Baz each have to be an interface
//     class. "An interface class shall be declared before it is implemented
//     or extended" (8.26.4), and the file declares no interface class, and
//     nothing else, named Bar, Blah or Baz.
//
// The file therefore breaks that "shall" of 8.26.4 three times, and "shall"
//   marks "mandatory requirements strictly to be followed in order to conform
//   to the standard" (1.5). This test takes that to mean a conforming tool
//   cannot accept the file, and expects an error; the LRM has no single
//   sentence that says so, and does not say whether one diagnostic or one per
//   name. Name resolution may happen during elaboration, so an
//   elaboration-category diagnostic satisfies the requirement too.
//
// Where the error points is a test convention, not an LRM rule: the LRM never
//   requires a diagnostic to carry a line. Line 6 is the only line of
//   SystemVerilog text and the file ends on it, so this test expects the
//   error on line 6 and none on lines 1-5.
//
// This holds for the file compiled on its own, as its metadata names it. A
//   compilation that first adds a file declaring interface classes Bar, Blah
//   and Baz is a different design.
//
// The fixture's metadata does not mark the file as expected to fail. This
//   test follows 8.26.4 on purpose: a red run here is an HLC deviation to
//   report, not a reason to weaken the test.
//
// Lines 1-5 are legal: one block comment (5.4).
//
// The file has no module, and "A design shall contain at least one top-level
//   module" (23.3.1). An elaborating run may report that, so that diagnostic
//   (HLC's ELAB_NO_TOP_LEVEL_MODULE) never counts as the required error, and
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
//   ReportsAnErrorForUndeclaredInterfaceClasses   at least one fatal, syntax
//                                                 or error diagnostic of any
//                                                 category but the 23.3.1
//                                                 one, on line 6
//   NoErrorsOnTheLegalLines1To5                   no fatal, syntax or error
//                                                 diagnostic outside
//                                                 elaboration on lines 1-5
//   NoCascadeErrors                               HLC error recovery, not an
//                                                 LRM rule: none past the end
//                                                 of the file, or without a
//                                                 line
//   SourceFileHasNoMacros                         one SourceFile, no macro
//                                                 definitions or usages
//   NoDesignObjectsDeclared                       no module, interface,
//                                                 program, primitive,
//                                                 configuration, checker or
//                                                 variable comes from this
//                                                 file
//
// No check is gated on Design::getElaborated(): the file has nothing that
// elaborates or reduces. The 23.3.1 error an elaborating run may report is
// left out, not asserted.
//
// WHAT IS NOT CHECKED, AND WHY
//
//   - Which code, which error-class severity, which phase and how many
//     diagnostics line 6 draws, whether Bar, Blah and Baz each draw their
//     own, which names they mention, and their message text and column. The
//     LRM requires no particular form for a diagnostic: "The compiler shall
//     maintain the current line number and file name of the file being
//     compiled" (22.12), but that information only "can be used for error
//     messages" (22.12), and no column is assigned to a diagnostic. Nearest
//     assertion: ReportsAnErrorForUndeclaredInterfaceClasses.
//   - Any object HLC records for the class declaration on line 6: a class
//     Foo, its implemented interface classes, or entries in the SourceFile's
//     includes and directives. The declaration is illegal, so whatever HLC
//     records for it is a model of illegal code, which this test does not
//     assert on. That line 6 declares nothing but a class is checked by
//     NoDesignObjectsDeclared. Nearest assertion:
//     ReportsAnErrorForUndeclaredInterfaceClasses.
//   - A package object for the compilation unit of this file. Foo is in the
//     compilation-unit scope (3.12.1), and the VPI object model represents a
//     compilation unit as a package with vpiUnit (37.10), although "the
//     compilation-unit scope is not a package" (3.12.1). Whether HLDB lists
//     one for this file is a tool convention, and it would be HLC's model of
//     the scope that holds the illegal line 6. Nearest assertion:
//     NoDesignObjectsDeclared.
//   - Run-time behavior. The file has no procedural code and no new (8.4), so
//     it creates no object and nothing in it exists only while simulation
//     time advances; this is permanently out of scope. Nearest assertion:
//     NoDesignObjectsDeclared.
//   - Elaboration-category diagnostics other than the required error. The
//     23.3.1 error for a design without a top-level module is legitimate
//     here. Nearest assertions: NoErrorsOnTheLegalLines1To5 and
//     NoCascadeErrors (every other error-class diagnostic).
//   - Warnings and informational diagnostics. The LRM neither requires nor
//     forbids them. Nearest assertion:
//     ReportsAnErrorForUndeclaredInterfaceClasses.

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
constexpr std::string_view kSourceFileName = "class_test_24.sv";

// The illegal class declaration, which is also the line where the file ends.
constexpr uint32_t kIllegalLine = 6;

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
uint32_t lineOf(const Event &event) {
  for (const EventArg &argument : event.getArguments()) {
    if (argument.m_line != 0) return argument.m_line;
  }
  return 0;
}

// True when HLC's event table gives 'event' a fatal, syntax or error severity.
bool isErrorClass(const Event &event) {
  const EventDefinition *const definition = event.getDefinition();
  if (definition == nullptr) return false;
  const EventSeverity severity = definition->m_severity;
  return (severity == EventSeverity::Fatal) || (severity == EventSeverity::Syntax) ||
         (severity == EventSeverity::Error);
}

// True when 'event' can be the error that the undeclared interface classes
// require: an error-class diagnostic of any category, elaboration included,
// other than the one for a design without a top-level module (23.3.1).
bool isRequiredErrorCandidate(const Event &event) {
  return isErrorClass(event) && (event.getType() != EventType::ElabNoTopLevelModule);
}

// True when 'event' is an error-class diagnostic outside HLC's elaboration
// category. Elaboration diagnostics are left out of the checks for unwanted
// errors because a design without a top-level module may draw one (23.3.1).
bool isSourceEvent(const Event &event) {
  if (!isErrorClass(event)) return false;
  const EventCategory *const category = event.getDefinition()->m_category;
  return (category == nullptr) || (category->m_name != std::string_view("Elab"));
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

class ClassTest24Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_24.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The diagnostics of the run, or nullptr.
  static const EventListener *getListener() { return (m_session == nullptr) ? nullptr : m_session->getEventListener(); }

  // Every diagnostic of the run, described; for failure messages.
  static std::string describeAllEvents() {
    if (getListener() == nullptr) return "no event listener";
    std::string description;
    for (const Event &event : getListener()->getEvents()) description += describeEvent(event);
    return description;
  }

  // Number of diagnostics that can be the required error (see
  // isRequiredErrorCandidate) and point at 'line'.
  static size_t countRequiredErrorCandidatesOnLine(uint32_t line) {
    if (getListener() == nullptr) return 0;
    size_t count = 0;
    for (const Event &event : getListener()->getEvents()) {
      if (isRequiredErrorCandidate(event) && (lineOf(event) == line)) ++count;
    }
    return count;
  }

  // Every error-class diagnostic outside elaboration (see isSourceEvent) on a
  // line from 'firstLine' to 'lastLine', described; empty when there is none. A
  // run without an event listener is reported, not passed.
  static std::string describeSourceErrorsOnLines(uint32_t firstLine, uint32_t lastLine) {
    if (getListener() == nullptr) return "no event listener";
    std::string description;
    for (const Event &event : getListener()->getEvents()) {
      const uint32_t line = lineOf(event);
      if (isSourceEvent(event) && (line >= firstLine) && (line <= lastLine)) description += describeEvent(event);
    }
    return description;
  }

  // Every error-class diagnostic outside elaboration (see isSourceEvent)
  // without a line (no location, or line 0), described; empty when there is
  // none. A run without an event listener is reported, not passed.
  static std::string describeUnlocatedSourceErrors() {
    if (getListener() == nullptr) return "no event listener";
    std::string description;
    for (const Event &event : getListener()->getEvents()) {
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

// Bar, Blah and Baz are implemented, but "An interface class shall be declared
// before it is implemented or extended" (8.26.4), and none of them is
// declared. The LRM does not say which kind of error, in which phase, or how
// many, so any fatal, syntax or error diagnostic on line 6 other than the
// 23.3.1 one satisfies it.
TEST_F(ClassTest24Test, ReportsAnErrorForUndeclaredInterfaceClasses) {
  EXPECT_GE(countRequiredErrorCandidatesOnLine(kIllegalLine), 1u) << "no error on line 6;" << describeAllEvents();
}

// IEEE 1800-2023 8.26 (p.211): "An interface class shall be declared before it is implemented or
// extended."
TEST_F(ClassTest24Test, ReportsTheUndefinedBaseClass) {
  EXPECT_NE(findEvent(EventType::CompUndefinedBaseClass, "Bar", 6, 22), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedBaseClass, "Blah", 6, 27), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedBaseClass, "Baz", 6, 33), nullptr);
}

// LRM: lines 1-5 are one block comment (5.4). An error on any of them would
// mean HLC rejected legal text.
TEST_F(ClassTest24Test, NoErrorsOnTheLegalLines1To5) {
  EXPECT_EQ(describeSourceErrorsOnLines(1, kIllegalLine - 1), "");
}

// HLC error recovery, not an LRM rule. The file ends on line 6, and the LRM
// does not define what a tool does after reporting an illegal declaration. An
// error past the end of the file, or one without a line, would be a cascade
// from it.
TEST_F(ClassTest24Test, NoCascadeErrors) {
  EXPECT_EQ(describeSourceErrorsOnLines(kIllegalLine + 1, kAnyLaterLine), "");
  EXPECT_EQ(describeUnlocatedSourceErrors(), "");
}

// ---------------------------------------------------------------------------
// The source file
// ---------------------------------------------------------------------------

// The file is read once (run configuration). It has no `define (22.5.1) and no
// macro usage. Its includes are not checked: line 6 is illegal (see WHAT IS
// NOT CHECKED).
TEST_F(ClassTest24Test, SourceFileHasNoMacros) {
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
// none of these keywords appears in the file. A variable at file level needs
// a data_declaration (A.2.1.3). Line 6 is illegal only because 8.26.4 wants
// Bar, Blah and Baz declared first, not because of its grammar: each of them
// matches interface_class_type (A.2.2.1), so the tokens of line 6 make up one
// complete class_declaration with nothing left over, and no reading of them
// yields any of these objects. Packages are not counted, and objects HLC may
// record for the class declaration itself are not checked (see WHAT IS NOT
// CHECKED).
TEST_F(ClassTest24Test, NoDesignObjectsDeclared) {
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
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
