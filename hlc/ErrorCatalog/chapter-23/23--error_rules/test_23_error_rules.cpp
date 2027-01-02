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

// Tests for the IEEE 1800-2023 Clause 23 error scenarios catalogued in
// docs/error_catalog.xml (rows 862, 864, 881).
//
// Scope: this file asserts ONLY that the diagnostic each catalog row
// requires is emitted. It deliberately makes no assertion about the shape
// of the compiled model. Exactly one TEST_F per catalog row, named
// Row<N>_... after that row and carrying a "catalog row N | clause |
// category" comment; that is the link between the catalog and this file.
//
// Fixture: 23--error_rules.sv (rows 862, 864, 881, and an initialized nettype
// output port, not a catalog row), compiled in one run by 23--error_rules.hlc.
//
// MissingArgument (rows 862, 864) is reported by HLC on the RefInstance
// of the instantiation. No test asserts the absence of a diagnostic,
// which would lock a gap in.
//
// Second suite, ModuleRulesIllegalTest (fixture 23--module-rules-illegal.hlc, source
// tests/Google/chapter-23/23--module-rules-illegal.sv): more Clause 23 port connections,
// hierarchical names, declarations and parameter overrides that break a "shall" or "illegal" rule,
// each checked at the offending code, with its own compile.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <cstdint>

namespace hlc {

class Chapter23ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "23--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 862: ref port left unconnected (23.3.3.2) --------------------------

TEST_F(Chapter23ErrorRulesTest, Row862_RefPortCannotBeLeftUnconnected) {
  // catalog row 862 | 23.3.3.2 | LINT
  // A ref port shall be connected to an equivalent variable data type and
  // cannot be left unconnected. Instance u (line 20) leaves r862_sub's ref
  // port r unconnected.
  EXPECT_NE(findEvent(EventType::MissingArgument, "r", 20, 12), nullptr)
      << "a ref port cannot be left unconnected (IEEE 1800-2023 23.3.3.2)";
}

// --- row 864: interface port left unconnected (23.3.3.4) --------------------

TEST_F(Chapter23ErrorRulesTest, Row864_InterfacePortCannotBeLeftUnconnected) {
  // catalog row 864 | 23.3.3.4 | LINT
  // An interface port shall always be connected to an interface instance or
  // a higher level interface port; it cannot be left unconnected. Instance
  // u (line 29) leaves r864_sub's interface port i unconnected.
  EXPECT_NE(findEvent(EventType::MissingArgument, "i", 29, 12), nullptr)
      << "an interface port cannot be left unconnected (IEEE 1800-2023 23.3.3.4)";
}

// --- row 881: defparam RHS parameter must be local to the defparam's module (23.10.1)

TEST_F(Chapter23ErrorRulesTest, Row881_DefparamRhsParameterMustBeLocalToDefparamModule) {
  // catalog row 881 | 23.10.1 | LINT
  // Parameters referenced on the right-hand side of a defparam shall be
  // declared in the same module as the defparam statement; 'o.q' is declared
  // in module r881_other, not in r881_top where the defparam statement lives.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r881_top"), nullptr)
      << "a defparam RHS parameter must be declared in the defparam's own module (IEEE 1800-2023 23.10.1)";
}

// --- initializer on an output port of a user-defined nettype (23.2.2) -------
// Not a catalog row: scenario pinit_m at the end of 23--error_rules.sv.

TEST_F(Chapter23ErrorRulesTest, InitializerOnNettypeOutputPortIsRejected) {
  // 23.2.2, Syntax 23-4 footnote 2 | COMP
  // Only a variable output port may be initialized. "output pinit_net pinit_o"
  // (line 48) declares a net of the nettype pinit_net, not a variable
  // (23.2.2.3: a nettype is not a data type), so "= 1.0" is illegal. Reported
  // at the initializer.
  EXPECT_NE(findEvent(EventType::IllegalPortInitializer, "pinit_o", 48), nullptr)
      << "an output port of a user-defined nettype is a net and cannot be initialized "
         "(IEEE 1800-2023 23.2.2)";
}

// -------------------------------------------------------------------------------------------------
// Tests for 23--module-rules-illegal.sv: port connections, hierarchical names, declarations and
// parameter overrides that break a "shall" or "illegal" rule of Clause 23. Every rule here is
// decidable from the source (declared ports, types, ranges and parameters); none needs elaboration.
//
// Checked: an error is reported at the offending code (line, and column where it is clear). Where
// no event type names the rule, any error-class event positioned on that line counts.
//
// The cases HLC does not report today are skipped with the reason, and assert the error the
// standard requires.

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

class ModuleRulesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "23--module-rules-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ModuleRulesIllegalTest, NamedConnectionToAnImplicitPort) {
  // 23.2.2.1: "Named port connections shall not be used for implicit ports unless the port_expression
  // is a simple identifier or escaped identifier" -- isub u(.a(s)); where the port is a[1:0].
  EXPECT_NE(findEvent(EventType::UnknownPort, "a", 131, 11), nullptr);
}

TEST_F(ModuleRulesIllegalTest, ConnectionToAPortTheModuleDoesNotHave) {
  // 23.3.2.2: "The port_name shall be the name specified in the module declaration."
  EXPECT_NE(findEvent(EventType::UnknownPort, "nosuch", 47, 17), nullptr);
}

TEST_F(ModuleRulesIllegalTest, PortConnectedTwice) {
  GTEST_SKIP() << "HLC accepts a port connected twice by name (IEEE 1800-2023 23.3.2.2)";
  // 23.3.2.2: "Multiple module instance port connections are not allowed." -- sub u(.a(s), .a(t), .y());
  EXPECT_TRUE(hasErrorOnLine(m_session, 51));
}

TEST_F(ModuleRulesIllegalTest, DotNameWithoutASignalEvenWithADefault) {
  // 23.3.2.3: "If a signal of the same name does not exist in the instantiating module, the port
  // connection shall not create an implicit net declaration and an error shall be issued, even if
  // the port has a specified default value." -- dsub u(.d);
  EXPECT_NE(findEvent(EventType::ImplicitPortConnectionUndeclared, "d", 54, 11), nullptr);
}

TEST_F(ModuleRulesIllegalTest, DotNameBetweenTypesThatAreNotEquivalent) {
  GTEST_SKIP() << "HLC accepts .a connecting an int to a logic [3:0] port (IEEE 1800-2023 23.3.2.3)";
  // 23.3.2.3: "The declarations on each side of the port connection shall have equivalent data types."
  EXPECT_TRUE(hasErrorOnLine(m_session, 59));
}

TEST_F(ModuleRulesIllegalTest, DotStarBetweenTypesThatAreNotEquivalent) {
  GTEST_SKIP() << "HLC accepts .* connecting an int to a logic [3:0] port (IEEE 1800-2023 23.3.2.4)";
  // 23.3.2.4: ".* ... is semantically equivalent to an implicit .name port connection for every port
  // declared in the instantiated module"; the .name rule of 23.3.2.3 requires equivalent data types.
  EXPECT_TRUE(hasErrorOnLine(m_session, 64));
}

TEST_F(ModuleRulesIllegalTest, ContinuousAssignmentToAVariableOnAnOutputPort) {
  GTEST_SKIP() << "HLC accepts a continuous assignment to a variable connected to an output port (IEEE 1800-2023 "
                  "23.3.3.2)";
  // 23.3.3.2: "A continuous assignment shall be implied when a variable is connected to the output
  // port of an instance. Procedural or continuous assignments to a variable connected to the output
  // port of an instance shall be illegal." -- assign v = 4'h1;
  EXPECT_NE(findEvent(EventType::MultipleContAssign, "v", 69), nullptr);
}

TEST_F(ModuleRulesIllegalTest, ProceduralAssignmentToAVariableOnAnOutputPort) {
  GTEST_SKIP() << "HLC accepts a procedural assignment to a variable connected to an output port (IEEE 1800-2023 "
                  "23.3.3.2)";
  // 23.3.3.2, same sentence -- initial v = 4'h2;
  EXPECT_NE(findEvent(EventType::MultipleAssigningProcesses, "v", 74), nullptr);
}

TEST_F(ModuleRulesIllegalTest, RefPortOnAVariableOfAnotherType) {
  GTEST_SKIP() << "HLC accepts an int variable on a ref logic [7:0] port (IEEE 1800-2023 23.3.3.2)";
  // 23.3.3.2: "A ref port shall be connected to an equivalent variable data type." -- rsub u(.r(i));
  EXPECT_TRUE(hasErrorOnLine(m_session, 78));
}

TEST_F(ModuleRulesIllegalTest, UnpackedPortDimensionSizeDiffers) {
  GTEST_SKIP() << "HLC accepts int a3[3] on an int p[4] port (IEEE 1800-2023 23.3.3.5)";
  // 23.3.3.5: "each dimension of the port shall have the same size as the corresponding dimension of
  // the array being connected."
  EXPECT_TRUE(hasErrorOnLine(m_session, 82));
}

TEST_F(ModuleRulesIllegalTest, UnpackedPortDimensionCountDiffers) {
  GTEST_SKIP() << "HLC accepts int a2[2][2] on an int p[4] port (IEEE 1800-2023 23.3.3.5)";
  // 23.3.3.5: "the port and the array connected to the port shall have the same number of unpacked
  // dimensions"
  EXPECT_TRUE(hasErrorOnLine(m_session, 86));
}

TEST_F(ModuleRulesIllegalTest, ModuleDoesNotMatchItsExternDeclaration) {
  GTEST_SKIP() << "HLC accepts a module whose port b differs in type from its extern declaration (IEEE 1800-2023 "
                  "23.5)";
  // 23.5: "An extern module declaration shall match the actual module declaration's port and
  // parameter lists in correspondence of names, positions, and their equivalent types."
  EXPECT_NE(findEvent(EventType::ExternPrototypeMismatch, 89), nullptr);
}

TEST_F(ModuleRulesIllegalTest, HierarchicalReferenceIntoAnAutomaticTask) {
  GTEST_SKIP() << "HLC accepts a hierarchical reference to a variable of an automatic task (IEEE 1800-2023 23.6)";
  // 23.6: "Objects declared in automatic tasks and functions are exceptions and cannot be accessed by
  // hierarchical name references." -- $display(automatic_ref.tk.loc);
  EXPECT_NE(findEvent(EventType::IllegalHierReference, 96, 20), nullptr);
}

TEST_F(ModuleRulesIllegalTest, HierarchicalReferenceIntoAChecker) {
  GTEST_SKIP() << "HLC accepts a hierarchical reference into a checker instance (IEEE 1800-2023 23.6)";
  // 23.6: "Hierarchical references into checkers (see Clause 17) shall not be permitted." --
  // $display(ci.inner);
  EXPECT_NE(findEvent(EventType::IllegalHierReference, 101, 20), nullptr);
}

TEST_F(ModuleRulesIllegalTest, InstanceSelectOutsideTheArray) {
  // 23.6: "The expression shall evaluate to one of the legal index values of the array." --
  // arr[5].y where arr is [0:3].
  EXPECT_NE(findEvent(EventType::IndexOutOfRange, 106, 20), nullptr);
}

TEST_F(ModuleRulesIllegalTest, TaskNamedAsAVariable) {
  GTEST_SKIP() << "HLC accepts a task with the name of a variable of the same module (IEEE 1800-2023 23.9)";
  // 23.9: "it is illegal ... to name a task the same as a variable within the same module"
  EXPECT_NE(findEvent(EventType::DuplicateDeclaration, "n", 110, 8), nullptr);
}

TEST_F(ModuleRulesIllegalTest, GateInstanceNamedAsItsOutputNet) {
  // 23.9: "it is illegal ... to give a gate instance the same name as the name of the net connected to
  // its output." -- and w(w, i1, i1);
  EXPECT_NE(findEvent(EventType::DuplicateDeclaration, "w", 115, 7), nullptr);
}

TEST_F(ModuleRulesIllegalTest, LocalParameterOverridden) {
  // 23.10.2.1: "Local parameters cannot be overridden"; LP is declared in the body of a module that
  // has a parameter port list (23.10). -- psub #(.LP(3)) u();
  EXPECT_NE(findEvent(EventType::CannotOverrideLocalParameter, "LP", 118, 10), nullptr);
}

TEST_F(ModuleRulesIllegalTest, OverrideOfAParameterTheModuleDoesNotHave) {
  // 23.10.2.2: "The name of the parameter shall be the name specified in the instantiated module."
  EXPECT_NE(findEvent(EventType::UnknownParameterOverride, "NOPE", 121, 11), nullptr);
}

TEST_F(ModuleRulesIllegalTest, DefparamRightHandSideIsAVariable) {
  GTEST_SKIP() << "HLC accepts a variable on the right-hand side of a defparam (IEEE 1800-2023 23.10.1)";
  // 23.10.1: "The expression on the right-hand side of defparam assignments shall be a constant
  // expression involving only numbers and references to parameters." -- defparam u.P = v;
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, 126, 18), nullptr);
}

TEST_F(ModuleRulesIllegalTest, ModuleBoundIntoAnInterface) {
  GTEST_SKIP() << "HLC accepts a module instantiation bound into an interface (IEEE 1800-2023 23.11)";
  // 23.11, Syntax 23-9 footnote 4: "If the bind_target_scope or the bind_target_instance is an
  // interface, then the bind_instantiation shall be an interface_instantiation or a
  // checker_instantiation." -- bind itf bm bm_i();
  EXPECT_NE(findEvent(EventType::IllegalBind, 128), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
