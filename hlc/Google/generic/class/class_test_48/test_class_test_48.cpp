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

// Test for tests/Google/generic/class/class_test_48.sv
//
// THE SOURCE
//
// Lines 1-7 are one-line comments with the license, lines 8-9 are blank and
// lines 10-14 are one block comment carrying the test metadata (tags 6.15 and
// 8.3). The SystemVerilog text is:
//
//   15: class pp_as_class_item;
//   16:  `undef EVIL_MACRO
//   17: endclass
//   18:
//   19: module test;
//   20: endmodule
//
// Line 20 ends with a line ending. The repository stores the file with LF
// line endings; a Windows checkout (core.autocrlf) turns them into CR LF. 5.3
// lists "newlines" as white space but does not name the carriage return, so
// this test treats CR LF as one line ending and asserts nothing about the CR
// itself.
//
// WHAT THE LRM (IEEE 1800-2023) SAYS ABOUT IT
//
// Line 16 is a compiler directive, not a class item:
//
//     undefine_compiler_directive ::= `undef text_macro_identifier
//
//   (Syntax 22-4, "not in Annex A".)
//   - "The ` character (the ASCII value 0x60, called grave accent) introduces
//     a language construct used to implement compiler directives" (5.6.4),
//     and `undef is one of them (22.1). "The compiler behavior dictated by a
//     compiler directive shall take effect as soon as the compiler reads the
//     directive" (5.6.4); nothing restricts where `undef may stand, so it may
//     stand inside a class declaration.
//   - EVIL_MACRO was never defined. "The directive `undef shall undefine the
//     specified text macro if previously defined by a `define compiler
//     directive within the compilation unit. An attempt to undefine a text
//     macro that was not previously defined using a `define compiler
//     directive can issue a warning" (22.5.2). So the line is legal: a tool
//     may warn, and need not.
//   - `undef is no use of a macro: a usage is "`text_macro_identifier" of a
//     defined macro (22.5.1), and undef names a directive, not a macro.
//
// Lines 15-17 are therefore a class_declaration (8.3, A.1.2) of
//   pp_as_class_item with no class item: no parameter, extends, implements or
//   member.
//
// The class lies outside any module, so it belongs to the compilation-unit
//   scope, which "contains all declarations that lie outside any other scope"
//   (3.12.1).
//
// Lines 19-20 are one module_declaration (A.1.2). test is never instantiated,
//   so it is a top-level module: "A design shall contain at least one
//   top-level module. A top-level module is implicitly instantiated once, and
//   its instance name is the same as the module name" (23.3.1).
//
// The directive does not change line numbering, so lines are numbered from 1
//   at the start of the file (22.12).
//
// HOW THE TEST OBSERVES IT
//
// The LRM's object model for a class definition (37.31) gives it the name
// vpiName, the property vpiVirtual, and the relations vpiExtends,
// vpiDerivedClasses, vpiParameter, vpiVariables, vpiMethods, vpiConstraint,
// vpiTypedef, vpiNamedEvent, vpiNamedEventArray and vpiInternalScope; the
// object model for an instance (37.10) gives a module instance vpiName,
// vpiDefName, vpiDefFile, vpiDefLineNo and a class defn relation. HLDB keeps
// each of these as a typed member of the object, so the test reads them
// through HLDB's typed getters (getName(), getVirtual(), getExtends(),
// getDerivedClasses(), getParameters(), getVariables(), getMethods(),
// getTypedefs(), getDefName() and so on) and identifies the kind of an object
// with getAnyType(). The preprocessor's view of the file is
// read from its SourceFile: its includes, macro definitions and macro
// instances.
//
// Every expected value comes from the source text and the LRM, so a red test
// means HLC deviates from the LRM.
//
// WHAT IS CHECKED (one fact per test, in source order)
//
//   CompilesWithoutErrors                     no fatal, syntax or error
//                                             diagnostic of any category
//   Lines15To17ClassIsAccepted                none on lines 15-17, the
//                                             `undef line included
//   ReportsTheUndefOfAnUnknownMacro           HLC's choice of the optional
//                                             22.5.2 warning:
//                                             PpUndefUnkownMacro for
//                                             EVIL_MACRO at 16:9
//   Lines19To20ModuleIsAccepted              none on lines 19-20
//   ReportsNoMisreadingDiagnostics            no syntax, "unknown macro",
//                                             keyword, identifier length or
//                                             non-ASCII diagnostic at any
//                                             severity
//   ReportsNoClassDiagnostics                 no duplicate class, missing base
//                                             class or label mismatch
//   ReportsNoDesignHierarchyDiagnostics       no duplicate design unit,
//                                             missing definition or missing
//                                             top-level module
//   SourceFileHasNoIncludesOrMacros           one SourceFile, no includes,
//                                             no macro definitions or usages
//   ClassIsDeclared                           exactly one class from this
//                                             file, a vpiClassDefn named
//                                             pp_as_class_item
//   ClassIsOnLines15To17                      it starts on line 15 and ends on
//                                             line 17
//   ClassIsNotVirtualAndExtendsNothing        vpiVirtual is false; no
//                                             extends, derived class or
//                                             parameter
//   ClassHasNoMembers                         no variable, method, constraint,
//                                             typedef, named event (array) or
//                                             internal scope
//   ModuleTestIsDeclared                      exactly one module from this
//                                             file, named test
//   ModuleTestIsOnLines19To20                 it starts on line 19 and ends on
//                                             line 20
//   ModuleTestIsEmpty                         no variable, net, parameter,
//                                             typedef or class defn in it
//   NoOtherDesignObjectsDeclared              nothing else in the design
//                                             comes from this file
//   TestIsTheOnlyTopLevelInstance             elaborated runs only: one
//                                             top-level instance, test, of the
//                                             definition test at line 19, with
//                                             no class defn in it
//
// Exactly one check is gated on Design::getElaborated():
// TestIsTheOnlyTopLevelInstance. The top-level instance is created by
// elaboration (23.3.1), so it genuinely exists only after it. It has no else
// branch: before elaboration there is no instance, and the LRM defines no
// value to assert for one. Everything the preprocessor and the parser
// establish (the macros, the class, the module, the names and the lines) is
// asserted unconditionally.
//
// WHAT IS NOT CHECKED, AND WHY
//
//   - That a tool must warn about undefining EVIL_MACRO, and warnings and
//     informational diagnostics in general. 22.5.2 says such an attempt "can
//     issue a warning", so a warning is allowed and not required; HLC's
//     warning is checked as HLC's own choice. Nearest assertions:
//     CompilesWithoutErrors, ReportsTheUndefOfAnUnknownMacro and
//     ReportsNoMisreadingDiagnostics.
//   - Any record HLC keeps of the `undef directive itself, such as an entry
//     in the SourceFile's directives. Syntax 22-4 is "not in Annex A", a
//     directive is no object of the VPI object model, and the LRM defines no
//     record of it. Nearest assertion: SourceFileHasNoIncludesOrMacros (the
//     directive is no macro definition and no macro usage).
//   - The implicit constructor. A class without an explicit new gets one, but
//     "the iteration over vpiMethods shall not include built-in methods for
//     which there is no explicit declaration" (37.31 detail 1). Nearest
//     assertion: ClassHasNoMembers (zero vpiMethods).
//   - vpiFullName of the class and of the instance. The full name is a
//     computed property that this suite does not assert. Nearest assertions:
//     ClassIsDeclared and TestIsTheOnlyTopLevelInstance (vpiName and
//     vpiDefName).
//   - A package object for the compilation unit of this file. The object
//     model represents a compilation unit as a package with vpiUnit (37.10),
//     although "the compilation-unit scope is not a package" (3.12.1);
//     whether HLDB lists one for this file is a tool convention, so only
//     packages with vpiUnit not TRUE are counted. Nearest assertion:
//     NoOtherDesignObjectsDeclared.
//   - Objects of the class (6.15). The file has no new (8.4), so it creates no
//     object, and objects only exist while a simulation runs; this is
//     permanently out of scope. Nearest assertion: ClassHasNoMembers.
//   - The location of the instance itself (vpiFile, vpiLineNo). A top-level
//     instance has no instantiation statement, so the LRM fixes only its
//     definition location. Nearest assertion: TestIsTheOnlyTopLevelInstance
//     (vpiDefFile and vpiDefLineNo).
//   - The comments on lines 1-14 (5.4) and columns. The LRM gives comments no
//     meaning. "The compiler shall maintain the current line number" (22.12);
//     the LRM keeps no column for a comment. Nearest assertions:
//     ClassIsOnLines15To17 and ModuleTestIsOnLines19To20, which hold only if
//     lines 1-14 were read as whole lines.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/checker_decl.h>
#include <hldb/class_defn.h>
#include <hldb/config_decl.h>
#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/interface.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/param_assign.h>
#include <hldb/preproc_macro_definition.h>
#include <hldb/preproc_macro_instance.h>
#include <hldb/program.h>
#include <hldb/source_file.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/udp_defn.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

namespace hlc {
namespace {
constexpr std::string_view kSourceFileName = "class_test_48.sv";

// The first and last line of the class declaration and of the module
// declaration.
constexpr uint32_t kClassFirstLine = 15;
constexpr uint32_t kClassLastLine = 17;

// The line of "`undef EVIL_MACRO" inside the class body.
constexpr uint32_t kUndefLine = 16;
constexpr uint32_t kModuleFirstLine = 19;
constexpr uint32_t kModuleLastLine = 20;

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

// The first object in 'collection' whose source location is the file under
// test, or nullptr.
template <typename T>
const T *findFromSourceFile(const hldb::CollectionT<T> *collection) {
  if (collection != nullptr) {
    for (const T *object : *collection) {
      if (endsWith(object->getFile(), kSourceFileName)) return object;
    }
  }
  return nullptr;
}

// Number of packages from the file under test that are declared packages,
// not the package object the model may use for a compilation unit (vpiUnit
// TRUE, 37.10).
template <typename T>
size_t countDeclaredPackagesFromSourceFile(const hldb::CollectionT<T> *packages) {
  size_t count = 0;
  if (packages != nullptr) {
    for (const T *package : *packages) {
      if (endsWith(package->getFile(), kSourceFileName) && (package->getAnyType() == hldb::AnyType::Package)) ++count;
    }
  }
  return count;
}

// The line a diagnostic points at, or 0 when it carries no location.
uint32_t lineOf(const Event &event) { return event.getArguments().empty() ? 0 : event.getArguments().front().m_line; }

// True when HLC's event table gives 'event' a fatal, syntax or error
// severity. Every category counts: the design has a top-level module, so not
// even elaboration has an error to report (23.3.1).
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

class ClassTest48Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_48.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Every error-class diagnostic on a line from 'firstLine' to 'lastLine',
  // described; empty when there is none. A run without an event listener is
  // reported, not passed.
  static std::string eventsOnLines(uint32_t firstLine, uint32_t lastLine) {
    const EventListener *const listener = (m_session == nullptr) ? nullptr : m_session->getEventListener();
    if (listener == nullptr) return "no event listener";
    std::string description;
    for (const Event &event : listener->getEvents()) {
      const uint32_t line = lineOf(event);
      if (isErrorClass(event) && (line >= firstLine) && (line <= lastLine)) description += describeEvent(event);
    }
    return description;
  }

  // Every error-class diagnostic, described; empty when there is none.
  static std::string allEvents() { return eventsOnLines(0, std::numeric_limits<uint32_t>::max()); }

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

  // The class declared in the file under test, or nullptr.
  static const hldb::ClassDefn *findClass() {
    return (m_unit == nullptr) ? nullptr : findFromSourceFile(m_unit->getClassDefns());
  }

  // The module declared in the file under test, or nullptr.
  static const hldb::Module *findModule() {
    return (m_design == nullptr) ? nullptr : findFromSourceFile(m_design->getAllModules());
  }
};

// ---------------------------------------------------------------------------
// Diagnostics
// ---------------------------------------------------------------------------

// Every line of the file is legal, the `undef of line 16 included (22.5.2),
// and the design has its top-level module, so nothing is fatal, a syntax error
// or an error, in any category.
TEST_F(ClassTest48Test, CompilesWithoutErrors) { EXPECT_EQ(allEvents(), ""); }

// Lines 15-17: a class_declaration (8.3, A.1.2) whose body holds only a
// compiler directive. Undefining a macro that was never defined "can issue a
// warning" (22.5.2), not an error.
TEST_F(ClassTest48Test, Lines15To17ClassIsAccepted) { EXPECT_EQ(eventsOnLines(kClassFirstLine, kClassLastLine), ""); }

// Line 16: `undef EVIL_MACRO of a macro never defined. 22.5.2 allows a warning ("can issue a warning");
// HLC issues it at the macro name. The warning is HLC's choice, not an LRM requirement.
TEST_F(ClassTest48Test, ReportsTheUndefOfAnUnknownMacro) {
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, "EVIL_MACRO", 16, 9), nullptr) << "`undef EVIL_MACRO, line 16";
}

// Lines 19-20: an empty module_declaration (A.1.2).
TEST_F(ClassTest48Test, Lines19To20ModuleIsAccepted) {
  EXPECT_EQ(eventsOnLines(kModuleFirstLine, kModuleLastLine), "");
}

// Removed test: ReportsNoMisreadingDiagnostics. It only asserted that
// diagnostics are absent (EXPECT_EQ(findEvent(...), nullptr)), which passes even
// when HLC never raises them and proves nothing about this file; see
// .claude/test_writing_guide.md, "Don't write checks that only assert a
// diagnostic is absent".
// That the file compiles without errors is checked by CompilesWithoutErrors.

// The class is declared once, extends nothing, and endclass has no label, so
// none of these diagnostics applies, at any severity.
TEST_F(ClassTest48Test, ReportsNoClassDiagnostics) {
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedClass), nullptr);
  EXPECT_EQ(findEvent(EventType::CompUndefinedBaseClass), nullptr);
  EXPECT_EQ(findEvent(EventType::CompUnmatchedLabel), nullptr);
}

// The class and the module are each declared once, nothing is instantiated,
// and test is a top-level module (23.3.1), so none of these diagnostics
// applies, at any severity.
TEST_F(ClassTest48Test, ReportsNoDesignHierarchyDiagnostics) {
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit), nullptr);
  EXPECT_EQ(findEvent(EventType::ElabMultiplyDefinedModule), nullptr);
  EXPECT_EQ(findEvent(EventType::ElabNoModuleDefinition), nullptr);
  EXPECT_EQ(findEvent(EventType::ElabNoTopLevelModule), nullptr);
}

// ---------------------------------------------------------------------------
// The source file
// ---------------------------------------------------------------------------

// The file is read once (run configuration). It has no `include (22.4) and no
// `define (22.5.1), so no macro definition; `undef is a directive (22.5.2),
// not a macro usage, so no macro instance either. HLDB records a `define and
// an `undef alike as a PreprocMacroDefinition and tells them apart by its type
// (vpiPMDDefine, vpiPMDUndef; see 22.5.2--undef-basic), so the one entry is the
// `undef of EVIL_MACRO on line 16, and none is a `define.
TEST_F(ClassTest48Test, SourceFileHasNoIncludesOrMacros) {
  const std::vector<const hldb::SourceFile *> sourceFiles = findSourceFiles();
  ASSERT_EQ(sourceFiles.size(), 1u);
  const hldb::SourceFile *const sourceFile = sourceFiles.front();

  EXPECT_EQ(sizeOf(sourceFile->getIncludes()), 0u);
  EXPECT_EQ(sizeOf(sourceFile->getPreprocMacroInstances()), 0u);

  ASSERT_EQ(sizeOf(sourceFile->getPreprocMacroDefinitions()), 1u);
  const hldb::PreprocMacroDefinition *const undef = sourceFile->getPreprocMacroDefinitions()->front();
  ASSERT_NE(undef, nullptr);
  EXPECT_EQ(undef->getType(), vpiPMDUndef);
  EXPECT_EQ(undef->getName(), std::string_view("EVIL_MACRO"));
  EXPECT_EQ(undef->getStartLine(), kUndefLine);
}

// ---------------------------------------------------------------------------
// Lines 15-17: class pp_as_class_item
// ---------------------------------------------------------------------------

// The file declares one class, pp_as_class_item (8.3). Its object is a class
// defn (37.31), whose vpiName is the class_identifier.
TEST_F(ClassTest48Test, ClassIsDeclared) {
  ASSERT_NE(m_design, nullptr);
  ASSERT_NE(m_unit, nullptr);
  EXPECT_EQ(countFromSourceFile(m_unit->getClassDefns()), 1u);

  const hldb::ClassDefn *const classDefn = findClass();
  ASSERT_NE(classDefn, nullptr);
  EXPECT_EQ(classDefn->getAnyType(), hldb::AnyType::ClassDefn);
  EXPECT_EQ(classDefn->getName(), "pp_as_class_item");
}

// "class pp_as_class_item;" is on line 15 and "endclass" on line 17.
TEST_F(ClassTest48Test, ClassIsOnLines15To17) {
  const hldb::ClassDefn *const classDefn = findClass();
  ASSERT_NE(classDefn, nullptr);

  EXPECT_TRUE(endsWith(classDefn->getFile(), kSourceFileName)) << classDefn->getFile();
  EXPECT_EQ(classDefn->getStartLine(), kClassFirstLine);
  EXPECT_EQ(classDefn->getEndLine(), kClassLastLine);
}

// "class pp_as_class_item;": no virtual, so vpiVirtual is false; no extends,
// so there is no extends object (37.31 detail 6); no other class extends it
// (37.31 detail 5); no parameter_port_list and no parameter item (37.31 detail
// 7).
TEST_F(ClassTest48Test, ClassIsNotVirtualAndExtendsNothing) {
  const hldb::ClassDefn *const classDefn = findClass();
  ASSERT_NE(classDefn, nullptr);

  EXPECT_FALSE(classDefn->getVirtual());
  EXPECT_EQ(classDefn->getExtends(), nullptr);
  EXPECT_EQ(sizeOf(classDefn->getDerivedClasses()), 0u);
  EXPECT_EQ(sizeOf(classDefn->getParameters()), 0u);
}

// The `undef directive is no class item, so the class has no members (8.2)
// and nothing else that 37.31 lets a class defn hold. The implicit
// constructor does not count: vpiMethods "shall not include built-in methods
// for which there is no explicit declaration" (37.31 detail 1).
TEST_F(ClassTest48Test, ClassHasNoMembers) {
  const hldb::ClassDefn *const classDefn = findClass();
  ASSERT_NE(classDefn, nullptr);

  EXPECT_EQ(sizeOf(classDefn->getVariables()), 0u);
  EXPECT_EQ(sizeOf(classDefn->getMethods()), 0u);
  EXPECT_EQ(sizeOf(classDefn->getConstraints()), 0u);
  EXPECT_EQ(sizeOf(classDefn->getTypedefs()), 0u);
  EXPECT_EQ(sizeOf(classDefn->getNamedEvents()), 0u);
  EXPECT_EQ(sizeOf(classDefn->getNamedEventArrays()), 0u);
  EXPECT_EQ(sizeOf(classDefn->getInternalScopes()), 0u);
}

// ---------------------------------------------------------------------------
// Lines 19-20: module test
// ---------------------------------------------------------------------------

// The file declares one module, test (A.1.2).
TEST_F(ClassTest48Test, ModuleTestIsDeclared) {
  ASSERT_NE(m_design, nullptr);
  EXPECT_EQ(countFromSourceFile(m_design->getAllModules()), 1u);

  const hldb::Module *const module = findModule();
  ASSERT_NE(module, nullptr);
  EXPECT_EQ(module->getName(), "test");
}

// "module test;" is on line 19 and "endmodule" on line 20.
TEST_F(ClassTest48Test, ModuleTestIsOnLines19To20) {
  const hldb::Module *const module = findModule();
  ASSERT_NE(module, nullptr);

  EXPECT_TRUE(endsWith(module->getFile(), kSourceFileName)) << module->getFile();
  EXPECT_EQ(module->getStartLine(), kModuleFirstLine);
  EXPECT_EQ(module->getEndLine(), kModuleLastLine);
}

// test has no ports, parameters or items. The class is declared outside it,
// in the compilation-unit scope (3.12.1), so test holds no class defn either.
TEST_F(ClassTest48Test, ModuleTestIsEmpty) {
  const hldb::Module *const module = findModule();
  ASSERT_NE(module, nullptr);

  EXPECT_EQ(sizeOf(module->getVariables()), 0u);
  EXPECT_EQ(sizeOf(module->getNets()), 0u);
  EXPECT_EQ(sizeOf(module->getParameters()), 0u);
  EXPECT_EQ(sizeOf(module->getTypedefs()), 0u);
  EXPECT_EQ(sizeOf(module->getClassDefns()), 0u);
}

// ---------------------------------------------------------------------------
// Nothing else is declared
// ---------------------------------------------------------------------------

// The file declares one class and one module, so no other design object comes
// from it. A compilation-unit package object (vpiUnit TRUE, 37.10) is not a
// declared package and is not counted.
TEST_F(ClassTest48Test, NoOtherDesignObjectsDeclared) {
  ASSERT_NE(m_design, nullptr);

  EXPECT_EQ(countFromSourceFile(m_design->getAllInterfaces()), 0u);
  EXPECT_EQ(countFromSourceFile(m_design->getAllPrograms()), 0u);
  EXPECT_EQ(countDeclaredPackagesFromSourceFile(m_design->getAllPackages()), 0u);
  EXPECT_EQ(countFromSourceFile(m_design->getAllUdps()), 0u);
  EXPECT_EQ(countFromSourceFile(m_design->getConfigs()), 0u);
  ASSERT_NE(m_unit, nullptr);
  EXPECT_EQ(countFromSourceFile(m_unit->getCheckerDecls()), 0u);

  EXPECT_EQ(countFromSourceFile(m_unit->getParameters()), 0u);
  EXPECT_EQ(countFromSourceFile(m_unit->getVariables()), 0u);
}

// ---------------------------------------------------------------------------
// Elaboration: the top-level instance
// ---------------------------------------------------------------------------

// test is never instantiated, so it is the design's top-level module: it "is
// implicitly instantiated once, and its instance name is the same as the
// module name" (23.3.1). The instance's definition is test, declared on line
// 19 of this file (vpiDefName, vpiDefFile, vpiDefLineNo, 37.10), and the class
// is not in it (3.12.1). The instance only exists after elaboration.
TEST_F(ClassTest48Test, TestIsTheOnlyTopLevelInstance) {
  ASSERT_NE(m_design, nullptr);
  if (m_design->getElaborated()) {
    ASSERT_EQ(countFromSourceFile(m_design->getTopModules()), 1u);
    const hldb::Module *const instance = findFromSourceFile(m_design->getTopModules());
    ASSERT_NE(instance, nullptr);

    EXPECT_EQ(instance->getName(), "test");
    EXPECT_EQ(instance->getDefName(), "test");
    EXPECT_TRUE(endsWith(instance->getDefFile(), kSourceFileName)) << instance->getDefFile();
    EXPECT_EQ(instance->getDefLineNo(), static_cast<int32_t>(kModuleFirstLine));
    EXPECT_EQ(sizeOf(instance->getClassDefns()), 0u);
  }
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
