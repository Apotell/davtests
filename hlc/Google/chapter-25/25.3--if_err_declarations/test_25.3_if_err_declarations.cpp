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

// Tests for tests/Google/chapter-25/25.3--if_err_declarations.sv
// Expected results follow IEEE 1800-2023 (25.3, 25.3.2, 25.3.3, 23.2.2, 23.3.2, 7.4.2,
// 37); they are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - ERR1: 'endinterface : other_if' on e1_if -> UnmatchedLabel naming e1_if at 32:11 (25.3: the
//     end label shall match the interface name)
//   - ERR2: e2_if declared twice -> MultiplyDefinedDesignUnit naming e2_if (3.13: one definitions
//     name space)
//   - ERR3: interface and module both named e3_name -> MultiplyDefinedDesignUnit naming e3_name
//   - ERR4: logic a declared twice in e4_if -> MultiplyDefinedVariable naming a at 56:9
//   - ERR5: module e5_leaf instantiated inside e5_if -> IllegalInstantiation naming u_leaf at 64:11
//     (25.3: modules can neither be declared nor instantiated in interfaces)
// Not checked:
//   - The diagnostic codes are HLC's choice; each test uses the code HLC defines for that rule
//   - Where ERR2/ERR3 are reported: the collision is between two whole declarations
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: if_err_declarations
//  19  :description: illegal interface declarations and interface contents
//  20  :should_fail_because: interface names must be unique and labelled correctly, items unique, and modules cannot be instantiated in interfaces
//  21  :tags: 25.3
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: endinterface label does not match the interface name
//  26  //   ERR2: same interface name declared twice
//  27  //   ERR3: interface and module share the same name
//  28  //   ERR4: same signal declared twice inside one interface
//  29  //   ERR5: module instantiated inside an interface
//  30
//  31  // ERR1
//  32  interface e1_if;
//  33    logic a;
//  34  endinterface : other_if
//  35
// clang-format on
//  36  // ERR2
//  37  interface e2_if;
//  38    logic a;
//  39  endinterface
//  40
//  41  interface e2_if;
//  42    logic b;
//  43  endinterface
//  44
//  45  // ERR3
//  46  interface e3_name;
//  47    logic a;
//  48  endinterface
//  49
//  50  module e3_name;
//  51  endmodule
//  52
//  53  // ERR4
//  54  interface e4_if;
//  55    logic a;
//  56    logic a;
//  57  endinterface
//  58
//  59  // ERR5
//  60  module e5_leaf;
//  61  endmodule
//  62
//  63  interface e5_if;
//  64    e5_leaf u_leaf();
//  65  endinterface
//  66
//  67  module top;
//  68    e1_if u1();
//  69    e2_if u2();
//  70    e4_if u4();
//  71    e5_if u5();
//  72  endmodule
//
// Suite InterfaceRulesIllegalTest, compiling 25--interface-rules-illegal.hlc:
// Tests for 25--interface-rules-illegal.sv: interfaces that break a rule of Clause 25 decidable from
// the source alone; none needs elaboration.
//
// Checked: an error is reported at the offending construct (line:column in the fixture). The cases
// HLC does not report yet are skipped with the reason, and assert the error the standard requires.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

class IfErrDeclarationsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.3--if_err_declarations.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: interface e1_if; ... endinterface : other_if
TEST_F(IfErrDeclarationsTest, MismatchedEndLabelIsRejected) {
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "e1_if", 32, 11), nullptr) << "label other_if does not match e1_if";
}

// ERR2: interface e2_if; ... endinterface (twice)
TEST_F(IfErrDeclarationsTest, DoubleInterfaceDeclarationIsRejected) {
  EXPECT_NE(findEvent(EventType::MultiplyDefinedDesignUnit, "e2_if"), nullptr)
      << "e2_if is declared twice in the definitions name space";
}

// ERR3: interface e3_name; and module e3_name;
TEST_F(IfErrDeclarationsTest, InterfaceAndModuleSameNameIsRejected) {
  EXPECT_NE(findEvent(EventType::MultiplyDefinedDesignUnit, "e3_name"), nullptr)
      << "modules and interfaces share the definitions name space";
}

// ERR4: logic a; logic a; inside e4_if
TEST_F(IfErrDeclarationsTest, DuplicateSignalIsRejected) {
  EXPECT_NE(findEvent(EventType::MultiplyDefinedVariable, "a", 56, 9), nullptr) << "a is declared twice in e4_if";
}

// ERR5: e5_leaf u_leaf(); inside interface e5_if
TEST_F(IfErrDeclarationsTest, ModuleInstanceInInterfaceIsRejected) {
  EXPECT_NE(findEvent(EventType::IllegalInstantiation, "u_leaf", 64, 11), nullptr)
      << "a module cannot be instantiated in an interface";
}

namespace {
// True when an error-class event (fatal, syntax or error severity) is positioned on 'line'.
bool hasErrorOnLine(ISession *session, uint32_t line) {
  for (const Event &event : session->getEventListener()->getEvents()) {
    const EventDefinition *const eventDefinition = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
    if ((eventDefinition == nullptr) || event.getArguments().empty()) continue;
    const EventSeverity severity = eventDefinition->m_severity;
    if ((severity != EventSeverity::Fatal) && (severity != EventSeverity::Syntax) &&
        (severity != EventSeverity::Error)) {
      continue;
    }
    if (event.getArguments().front().m_line == line) return true;
  }
  return false;
}
}  // namespace

class InterfaceRulesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25--interface-rules-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(InterfaceRulesIllegalTest, PackageImportNotFollowedByAPortList) {
  GTEST_SKIP() << "HLC accepts 'interface i_imp import p::*; ;' (IEEE 1800-2023 25.3, Syntax 25-1 footnote 1)";
  // Syntax 25-1 footnote 1: "A package_import_declaration in a module_ansi_header,
  // interface_ansi_header, or program_ansi_header shall be followed by a parameter_port_list or
  // list_of_port_declarations, or both." No event type names this rule, so any error-class event
  // on line 29 counts.
  EXPECT_TRUE(hasErrorOnLine(m_session, 29));
}

TEST_F(InterfaceRulesIllegalTest, TimeunitAfterAnItemDoesNotMatch) {
  // Syntax 25-1 footnote 3: "A timeunits_declaration shall be legal as a ... non_port_interface_item
  // ... only if it repeats and matches a previous timeunits_declaration within the same time
  // scope." Line 37: 'timeunit 1ps;' after 'timeunit 1ns;' (line 35) and an item.
  EXPECT_NE(findEvent(EventType::IllegalTimescale, "i_tu", 37, 3), nullptr);
}

TEST_F(InterfaceRulesIllegalTest, DefaultNeededButNotInPrototype) {
  GTEST_SKIP() << "HLC takes the default of b from the declaration when the modport prototype gives none "
                  "(IEEE 1800-2023 25.7)";
  // 25.7: "If a default argument value is needed in a subroutine call, it shall be specified in the
  // prototype." Line 50: 's.f(1)' omits b; only the declaration (line 42) gives b a default.
  EXPECT_NE(findEvent(EventType::MissingArgument, "b", 50, 15), nullptr);
}

TEST_F(InterfaceRulesIllegalTest, UntypedAssignmentPatternAsModportExpression) {
  GTEST_SKIP() << "HLC accepts an untyped assignment pattern as a modport expression (IEEE 1800-2023 25.5.4)";
  // 25.5.4: "The self-determined type of the port expression becomes the type for the port. The port
  // expression shall not be considered an assignment-like context." 10.9: "An assignment pattern
  // has no self-determined data type, but can be used as one of the sides in an assignment-like
  // context". Line 56: '.P('{a, b})'.
  EXPECT_NE(findEvent(EventType::UntypedAssignmentPattern, 56, 23), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
