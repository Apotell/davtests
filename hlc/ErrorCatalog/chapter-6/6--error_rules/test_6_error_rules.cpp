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

// Tests for the IEEE 1800-2023 Clause 6 error scenarios catalogued in the SV
// error catalog (filtered set), rows 8-32.
//
// Scope: as with the Chapter 3 catalog tests (see test_3_error_rules.cpp),
// this file mainly asserts that the diagnostic each catalog row requires is
// emitted. Row 12 also checks that its legal declarations are built as nets.
//
// Fixtures (all four compiled in one run by 6--error_rules.hlc):
//   6--error_rules.sv       rows 8-12, 14-17, 19-24, 26-32, and the nettype-as-data-type
//                           and net-type-keyword-with-nettype scenarios (not catalog rows)
//   6--error_rules_inv2.sv  row 13 -- bit-select of a vectored net
//   6--error_rules_inv3.sv  row 18 -- hierarchical reference to a type
//   6--error_rules_inv4.sv  row 25 -- statement precedes its declaration
//
// Rows 18 and 25 are kept apart because HLC's grammar rejects them outright
// (a PARSE-level, not semantic, result); row 13's catalog source used
// "logic vectored" (a variable, not a net), which does not even reach this
// row's rule, so it is rewritten there as a proper net declaration. Files
// are parsed independently, so none of the three can affect the shared
// fixture.
//
// Policy: every TEST_F below runs unconditionally -- there is no GTEST_SKIP()
// anywhere in this file. A row whose diagnostic HLC does not implement yet is
// left to FAIL, with the comment above its assertion marked "EXPECTED TO
// FAIL" and explaining the gap; that failure is the coverage record for the
// gap, not a soft skip. Rows 18 and 25 pass because HLC's grammar already
// rejects those two constructs (as a syntax error, not the named semantic
// diagnostic). Rows 8, 9, 10, 11, 12, 13, 14, 15, 16, 17,
// 21 (const-variable half), 22, 23, 24, 26, 28 (continuous-assignment half),
// 29, 30, 31, and 32 are additionally implemented in HLC and pass --
// see each row's own comment for what HLC checks.
// Also checked, outside the catalog: a value parameter's default that names a net or a variable (6.20.2),
// with the legal defaults built as parameters.
// Rows 19 and 27 are blocked on genuine HLDB model gaps rather than being
// simple post-pass omissions -- see each row's own comment. Row 20 remains
// blocked on the separate, pre-existing MultiplyDefinedTypedef defect.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/enum_const.h>
#include <hldb/expr.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/type_parameter.h>
#include <hldb/typedef.h>
#include <hldb/typespec.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class Chapter6ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 8: assignment to an input port variable (6.5) ---------------------

TEST_F(Chapter6ErrorRulesTest, Row8_AssignmentToInputPortVariableIsRejected) {
  // catalog row 8 | 6.5 | COMP
  // HLC reports this by checking every Assignment whose LHS resolves
  // to a Variable, checking the enclosing Module's own Ports for one whose
  // direction is input and whose low-connection resolves to that same
  // Variable object.
  EXPECT_NE(findEvent(EventType::AssignmentToInputPort, "r8_d"), nullptr)
      << "an input port variable cannot be the target of an assignment (IEEE 1800-2023 6.5)";
}

// --- rows 9-10: user-defined nettype restrictions (6.6.7) -------------------

TEST_F(Chapter6ErrorRulesTest, Row9_NettypeDataTypeMustBeValid) {
  // catalog row 9 | 6.6.7 | COMP
  // HLC reports this by checking every nettype-marked TypedefTypespec,
  // deny-listing string/class/chandle/event and non-fixed-size array data
  // types. Does not recursively validate a struct/union data type's own
  // members, so those are always accepted here rather than guessed at.
  EXPECT_NE(findEvent(EventType::IllegalNettypeDataType, "r9_badnet"), nullptr)
      << "a string is not a valid nettype data type (IEEE 1800-2023 6.6.7)";
}

TEST_F(Chapter6ErrorRulesTest, Row10_NettypeResolutionFunctionSignatureMustMatch) {
  // catalog row 10 | 6.6.7 | COMP
  // r10_bad returns int, not r10_t, for a nettype declared with data type
  // r10_t; HLC's own '-d db' lint separately flags r10_t with an unrelated
  // HLDB:0119 note, not tied to this row's rule.
  //
  // HLC reports this by checking every nettype-marked TypedefTypespec
  // with a resolution function, comparing the function's return typespec
  // against the nettype's own data typespec.
  EXPECT_NE(findEvent(EventType::IllegalNettypeResolutionFunction, "r10_wt"), nullptr)
      << "a nettype resolution function must return the nettype's data type (IEEE 1800-2023 6.6.7)";
}

// --- row 11: interconnect net used procedurally/continuously (6.6.8) -------

TEST_F(Chapter6ErrorRulesTest, Row11_InterconnectNetCannotBeAssignedOrRead) {
  // catalog row 11 | 6.6.8 | COMP
  // HLC reports this by checking every RefObj resolving to an
  // interconnect-typed Net, walking its parent chain for an enclosing
  // ContAssign or Process (Initial/Always/Final/etc). Both 'assign r11_w1 = 1'
  // and '$display(r11_w1)' are rejected.
  EXPECT_NE(findEvent(EventType::IllegalInterconnectUse, "r11_w1"), nullptr)
      << "an interconnect net cannot be assigned or read directly (IEEE 1800-2023 6.6.8)";
}

// --- row 12: invalid net data types (6.7.1) --------------------------------

TEST_F(Chapter6ErrorRulesTest, Row12_NetWithTwoStateOrRealDataTypeIsRejected) {
  // catalog row 12 | 6.7.1 | COMP
  // Both 'wire bit r12_b' and 'wire real r12_r' are rejected.
  EXPECT_NE(findEvent(EventType::IllegalNetDataType, "r12_r", 56, 13), nullptr)
      << "real is not a valid data type for a built-in-nettype net (IEEE 1800-2023 6.7.1)";
  // IEEE 1800-2023 6.7.1 (p.103): "A valid data type for a net shall be one of the following: a) A
  // 4-state integral type ... b) A fixed-size unpacked array or unpacked structure or union ...".
  // `bit` is a 2-state type, so `wire bit r12_b` (line 55) is not a valid net.
  EXPECT_NE(findEvent(EventType::IllegalNetDataType, "r12_b", 55, 12), nullptr)
      << "bit is a 2-state type, not a valid data type for a built-in-nettype net (IEEE 1800-2023 6.7.1)";
}

TEST_F(Chapter6ErrorRulesTest, Row12_NetDataTypeRuleFollowsTypedefsEnumsAndAggregates) {
  // catalog row 12 | 6.7.1 | COMP
  // Module r12b_m. 6.7.1 (p.103): a valid net data type is "a) A 4-state integral type, including,
  // for example, a packed array or packed structure" or "b) A fixed-size unpacked array or unpacked
  // structure or union, where each element has a valid data type for a net". 6.11.2: logic, reg,
  // integer and time are the 4-state types; byte, shortint, int, longint and bit are 2-state.
  // 7.2.1: a packed structure of 2-state members only is 2-state. 6.19: an enum declared without a
  // base type has the base type int.
  struct Expected {
    const char *m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"r12b_byte", 347, 13},     {"r12b_shortint", 348, 17}, {"r12b_int", 349, 12},
      {"r12b_longint", 350, 16},  {"r12b_realtime", 351, 17}, {"r12b_string", 352, 15},
      {"r12b_p2", 353, 18},       {"r12b_ubad", 354, 20},     {"r12b_eint", 355, 20},
      {"r12b_tint", 356, 19},     {"r12b_aint", 357, 12},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::IllegalNetDataType, e.m_name, e.m_line, e.m_column), nullptr)
        << e.m_name << " does not have a valid data type for a net (IEEE 1800-2023 6.7.1)";
  }
}

TEST_F(Chapter6ErrorRulesTest, Row12_InputPortWithOnlyADataTypeIsANetOfThatType) {
  // catalog row 12 | 23.2.2.3, 6.7.1 | COMP
  // 23.2.2.3 (p.735): "For input and inout ports, the port shall default to a net of default net
  // type." 'input bit r12b_in' is therefore 'input wire bit r12b_in', and bit is 2-state.
  EXPECT_NE(findEvent(EventType::IllegalNetDataType, "r12b_in", 371, 30), nullptr)
      << "an input port declared as 'input bit' is a net of a 2-state type (IEEE 1800-2023 23.2.2.3, 6.7.1)";
  // 'input chandle r16_h' (row 16) is likewise a net, and chandle is not a valid net data type.
  EXPECT_NE(findEvent(EventType::IllegalNetDataType, "r16_h", 108, 28), nullptr)
      << "an input port declared as 'input chandle' is a net of a non-integral type (IEEE 1800-2023 23.2.2.3, 6.7.1)";
}

TEST_F(Chapter6ErrorRulesTest, Row12_ValidNetDataTypesBuildNets) {
  // catalog row 12 | 6.7.1, 7.2.1, 7.3.1, 6.6.7 | COMP
  // The legal declarations of module r12b_m are nets: 4-state atoms, a packed struct or union with
  // a 4-state member, an unpacked struct of 4-state members, an enum with a logic base type, a
  // typedef of logic [3:0] and fixed-size arrays of logic (one sized by $clog2) are wire nets;
  // r12b_rn is a net of the user-defined nettype r12b_rnet, whose data type real is allowed by 6.6.7.
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("r12b_m", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  for (const char *const name : {"r12b_integer", "r12b_time", "r12b_p4", "r12b_u4", "r12b_uok", "r12b_elog",
                                 "r12b_tnib", "r12b_alog", "r12b_clog"}) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(name, m->getNets());
    ASSERT_NE(net, nullptr) << name << " is not built as a net";
    EXPECT_EQ(net->getNetType(), vpiWire) << name;
  }
  const hldb::Net *const rn = hldb::findByName<hldb::Net>("r12b_rn", m->getNets());
  ASSERT_NE(rn, nullptr);
  EXPECT_EQ(rn->getNetType(), vpiNettypeNet);
  const hldb::Typedef *const nettype = hldb::getNettype(rn);
  ASSERT_NE(nettype, nullptr);
  EXPECT_EQ(nettype->getName(), std::string_view("r12b_rnet"));

  // 23.2.2.3: 'input logic r12b_in_ok' is a wire net of a 4-state type.
  const hldb::Module *const pm = hldb::findByDefName<hldb::Module>("r12b_port_m", m_design->getAllModules());
  ASSERT_NE(pm, nullptr);
  const hldb::Net *const in = hldb::findByName<hldb::Net>("r12b_in_ok", pm->getNets());
  ASSERT_NE(in, nullptr);
  EXPECT_EQ(in->getNetType(), vpiWire);
}

// --- row 13: bit-select of a vectored net (6.9.2) ---------------------------

TEST_F(Chapter6ErrorRulesTest, Row13_BitSelectOfVectoredNetMayBeDisallowed) {
  // catalog row 13 | 6.9.2 | COMP
  // The rule is permissive ("an implementation MAY ... disallow"), so
  // accepting the bit-select is standard-conformant; this is recorded as a
  // gap only because the catalog names a dedicated error code for tools that
  // choose to enforce it. See 6--error_rules_inv2.sv for why the fixture is
  // a rewritten "wire vectored", not the catalog's original "logic vectored".
  //
  // HLC reports this by checking every BitSelect whose prefix resolves
  // to a Net with getExplicitVectored() set. Reported as a WARNING, matching the permissive "may disallow" wording above
  // -- not reporting would have been equally standard-conformant, but this
  // implementation chooses to exercise the optional check.
  EXPECT_NE(findEvent(EventType::IllegalVectoredSelect, "r13_a"), nullptr)
      << "a bit-select of a vectored net (IEEE 1800-2023 6.9.2)";
}

// --- rows 14-15: real variables in edge controls and selects (6.12) --------

TEST_F(Chapter6ErrorRulesTest, Row14_EdgeEventControlOnRealVariableIsRejected) {
  // catalog row 14 | 6.12 | COMP
  // Reference: an existing case for this exact gap is already in
  // hlc/Google/chapter-6/6.12--real_edge/test_6.12_real_edge.cpp
  // (CompilerShouldRejectPosedgeOnRealVariableButDoesNot), kept here too for
  // this catalog's own row-by-row coverage.
  //
  // HLC reports this by checking every EventControl whose operand
  // resolves to a real-typed Variable and carries an explicit posedge/
  // negedge/edge qualifier.
  EXPECT_NE(findEvent(EventType::IllegalEdgeOnReal, "r14_r"), nullptr)
      << "an edge control cannot be applied to a real variable (IEEE 1800-2023 6.12)";
}

TEST_F(Chapter6ErrorRulesTest, Row15_RealIndexExpressionInSelectIsRejected) {
  // catalog row 15 | 6.12 | COMP
  // Reference: an existing case for this exact gap is already in
  // hlc/Google/chapter-6/6.12--real_bit_select_idx/test_6.12_real_bit_select_idx.cpp
  // (CompilerShouldRejectRealTypedBitSelectIndexButDoesNot), kept here too for
  // this catalog's own row-by-row coverage.
  //
  // HLC's '-d db' lint separately reports an HLDB:0105 note naming r15_idx,
  // but that is not this row's diagnostic and carries no ERR/WRN severity.
  //
  // HLC reports this by checking every BitSelect whose index expression is
  // real-typed -- the same shape the HLDB note above names, here raised as a
  // COMP_* compile error. Scoped to exclude a prefix whose own typespec is a
  // non-fixed-size (dynamic/queue/associative) ArrayTypespec, since a
  // wildcard-index associative array's key lookup (row 38, 7.8.1) shares the
  // same BitSelect model shape but is a different rule -- verified this does
  // not false-positive on chapter-7's 'r38_aa[r38_r]'.
  EXPECT_NE(findEvent(EventType::IllegalRealSelectIndex, "r15_idx", 103, 19), nullptr)
      << "a real expression cannot index a bit-select (IEEE 1800-2023 6.12)";
  // The model check reports the same rule on the index itself.
  EXPECT_NE(findEvent(EventType::RealTypeAsSelect, "r15_idx", 103, 25), nullptr)
      << "the real-typed index of the bit-select is reported (IEEE 1800-2023 6.12)";
}

// --- rows 16-17: chandle restrictions (6.14) --------------------------------

TEST_F(Chapter6ErrorRulesTest, Row16_ChandlePortIsRejected) {
  // catalog row 16 | 6.14 | COMP
  // HLC reports this by checking every Port whose low-connection
  // resolves to a chandle-typed Variable.
  EXPECT_NE(findEvent(EventType::IllegalChandleUse, "r16_h"), nullptr)
      << "a port cannot have the chandle data type (IEEE 1800-2023 6.14)";
}

TEST_F(Chapter6ErrorRulesTest, Row17_RelationalOperatorOnChandleIsRejected) {
  // catalog row 17 | 6.14 | COMP
  // HLC reports this by checking every relational Operation
  // (vpiLtOp/vpiGtOp/vpiLeOp/vpiGeOp) with a chandle-typed operand -- only
  // equality/inequality against another chandle or null is permitted.
  EXPECT_NE(findEvent(EventType::IllegalOperandType, "r17_h1"), nullptr)
      << "a relational operator cannot be applied to chandle operands (IEEE 1800-2023 6.14)";
}

// --- row 19: forward typedef / actual type mismatch (6.18) ------------------

TEST_F(Chapter6ErrorRulesTest, Row19_ForwardTypedefMismatchIsRejected) {
  // catalog row 19 | 6.18 | COMP
  // The forward declaration keeps its keyword (vpiTypedefKind); the definition is a struct.
  EXPECT_NE(findEvent(EventType::ForwardTypedefMismatch, "r19_e_t"), nullptr)
      << "the actual type must conform to its forward enum declaration (IEEE 1800-2023 6.18)";
}

// --- row 20: scope resolution on an incomplete forward type (6.18) ---------

TEST_F(Chapter6ErrorRulesTest, Row20_ScopeResolutionOnIncompleteForwardTypeIsRejected) {
  // catalog row 20 | 6.18 | COMP
  // r20_c::T is used in a declaration (not a typedef) before class r20_c is defined.
  EXPECT_NE(findEvent(EventType::IllegalScopeResolutionPrefix, "r20_c"), nullptr)
      << "'C::T' outside a typedef/type-operator context needs C to resolve to a class "
         "(IEEE 1800-2023 6.18)";
}

TEST_F(Chapter6ErrorRulesTest, Row20_ScopeResolutionOnForwardClassTypedefIsRejected) {
  // catalog row 20 | 6.18, 8.23 | COMP
  // Module r20b_m: 'typedef class r20b_c;' and 'typedef interface class r20b_i;'
  // are forward typedefs, incomplete until their classes are defined below the
  // uses. r20b_c::T as a class property type and r20b_i::T as an argument type
  // are neither a typedef, a type operator nor a type parameter assignment.
  EXPECT_NE(findEvent(EventType::IllegalScopeResolutionPrefix, "r20b_c", 323, 5), nullptr)
      << "class property 'r20b_c::T r20b_x;' before class r20b_c is defined (IEEE 1800-2023 6.18)";
  EXPECT_NE(findEvent(EventType::IllegalScopeResolutionPrefix, "r20b_i", 324, 26), nullptr)
      << "argument type 'r20b_i::T' before interface class r20b_i is defined (IEEE 1800-2023 6.18)";
}

// --- row 21: non-constant enum value expression (6.19) ----------------------

TEST_F(Chapter6ErrorRulesTest, Row21_HierarchicalNameAndConstVarInEnumValueAreRejected) {
  // catalog row 21 | 6.19 | COMP
  // r21_m's hierarchical enum value 'u.P' also fails a generic name bind
  // (FailedToBind, line 128 column 19) -- a different, incidental
  // failure, not this row's rule.
  //
  // Const-variable half only: HLC checks every EnumTypespec's EnumConsts,
  // flagging a value that directly references a Variable with
  // getConstantVariable() set. The event names the enum-typed Variable
  // (r21_e), since the EnumTypespec itself is anonymous. The hierarchical-name half of this
  // row is not separately implemented -- it already surfaces as
  // FailedToBind, per the comment above.
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, "r21_e"), nullptr)
      << "an enum value cannot use a hierarchical name or a const variable (IEEE 1800-2023 6.19)";
}

// --- row 22: specparam used in a parameter expression (6.20.5) -------------

TEST_F(Chapter6ErrorRulesTest, Row22_SpecparamInParameterExpressionIsRejected) {
  // catalog row 22 | 6.20.5 | COMP
  // Line 181: "parameter r22_regsize = r22_dhold + 1.0;". The event names the
  // specparam that is used (r22_dhold), at the position of that use.
  EXPECT_NE(findEvent(EventType::IllegalSpecparamUse, "r22_dhold", 181, 27), nullptr)
      << "a specparam cannot appear in a parameter's constant expression (IEEE 1800-2023 6.20.5)";
}

// --- row 23: write to a const variable (6.20.6) -----------------------------

TEST_F(Chapter6ErrorRulesTest, Row23_WriteToConstVariableIsRejected) {
  // catalog row 23 | 6.20.6 | COMP
  // HLC reports this by checking every Assignment whose LHS resolves
  // to a Variable with getConstantVariable() set. The variable's own
  // initializer (Variable::getValue()) is not modeled as an Assignment, so
  // it is naturally excluded -- only a genuine, separate Assignment
  // statement targeting the const variable is flagged.
  EXPECT_NE(findEvent(EventType::AssignmentToConst, "r23_c"), nullptr)
      << "a const variable cannot be assigned after initialization (IEEE 1800-2023 6.20.6)";
}

// --- row 24: illegal use of the $ unbounded literal (6.20.7) ---------------

TEST_F(Chapter6ErrorRulesTest, Row24_UnboundedLiteralMisuseIsRejected) {
  // catalog row 24 | 6.20.7 | COMP
  // HLC makes two independent checks: (1) any parameter assigned $
  // whose own typespec is not a simple bit-vector type (logic/bit/int) --
  // catches 'parameter real r24_rp = $'; (2) any queue ArrayTypespec whose
  // size bound resolves to a parameter from check (1)'s collected set --
  // catches 'int r24_q[$:r24_r2]', reported using the queue's own declaring
  // Variable name (r24_q), since the ArrayTypespec itself is anonymous.
  ASSERT_NE(findEvent(EventType::IllegalUnboundedLiteral, "r24_q"), nullptr)
      << "a $-valued parameter cannot be used as a queue bound (IEEE 1800-2023 6.20.7)";
  // 6.20.7: "$ may be assigned to a value parameter of a simple bit vector
  // type (see 6.11.1)." Line 201, "parameter real r24_rp = $;": real is not a
  // simple bit vector type.
  EXPECT_NE(findEvent(EventType::IllegalUnboundedLiteral, "r24_rp", 201, 18), nullptr)
      << "$ cannot be assigned to a real parameter (IEEE 1800-2023 6.20.7)";
}

// --- row 26: hierarchical reference into an unnamed block (6.21) -----------

TEST_F(Chapter6ErrorRulesTest, Row26_HierarchicalReferenceIntoUnnamedBlockIsRejected) {
  // catalog row 26 | 6.21 | COMP
  // r26_top's 'u.r26_v' separately fails a generic name bind
  // (FailedToBind, line 169 column 13) -- HLC cannot resolve the
  // reference at all, but not via this row's dedicated rule.
  //
  // Since the RefObj's trailing path element is left
  // permanently unbound (per the FailedToBind above), HLC falls back
  // to name matching: collect every Variable declared directly inside an
  // unnamed Begin block anywhere in the design, then match the unbound
  // trailing path element's name against that set.
  EXPECT_NE(findEvent(EventType::IllegalHierReference, "r26_v"), nullptr)
      << "a variable in an unnamed block cannot be named hierarchically (IEEE 1800-2023 6.21)";
}

// --- row 27: missing lifetime keyword on an initialized declaration (6.21) -

TEST_F(Chapter6ErrorRulesTest, Row27_MissingLifetimeKeywordIsRejected) {
  // catalog row 27 | 6.21 | COMP
  // 'int r27_svar2 = 2;' in an initial block: a static variable with an initializer in a procedural
  // block needs an explicit static or automatic keyword.
  EXPECT_NE(findEvent(EventType::MissingLifetimeKeyword, "r27_svar2"), nullptr)
      << "an initialized variable needs an explicit lifetime keyword here (IEEE 1800-2023 6.21)";
}

// --- row 28: illegal assignment to automatic/dynamic targets (6.21) --------

TEST_F(Chapter6ErrorRulesTest, Row28_ContinuousOrNonblockingWriteToAutomaticTargetIsRejected) {
  // catalog row 28 | 6.21 | COMP
  // IEEE 1800-2023 6.21: "Automatic variables and elements of dynamically
  // sized array variables shall not be written with nonblocking, continuous,
  // or procedural continuous assignments." Variables declared in an automatic
  // task are automatic (same subclause). The fixture breaks the rule twice:
  //   251: assign r28_dyn[0] = 1;   continuous write to a dynamic array element
  //   252: r28_a <= 1;              nonblocking write to a local of 'task automatic'
  EXPECT_NE(findEvent(EventType::IllegalAssignmentTarget, "r28_dyn"), nullptr)
      << "a dynamic array element cannot be the target of a continuous assignment (IEEE 1800-2023 "
         "6.21)";
  EXPECT_NE(findEvent(EventType::IllegalAssignmentTarget, "r28_a", 252, 38), nullptr)
      << "an automatic variable cannot be written with a nonblocking assignment (IEEE 1800-2023 "
         "6.21)";
}

TEST_F(Chapter6ErrorRulesTest, Row28_NonblockingWriteToForLoopVariableIsRejected) {
  // catalog row 28 | 6.21 | COMP
  // IEEE 1800-2023 6.21: "declared for loop variables ... are by default
  // automatic", and automatic variables "shall not be written with
  // nonblocking ... assignments". Scenario r28b_m:
  //   416: for (int r28b_i = 0; ...) r28b_i <= 1;
  EXPECT_NE(findEvent(EventType::IllegalAssignmentTarget, "r28b_i", 416, 48), nullptr)
      << "a for loop variable is automatic and cannot be written with a nonblocking assignment "
         "(IEEE 1800-2023 6.21)";
}

// --- row 29: dynamic variable referenced outside a procedural block (6.21) -

TEST_F(Chapter6ErrorRulesTest, Row29_DynamicVariableReferencedOutsideProceduralBlockIsRejected) {
  // catalog row 29 | 6.21 | COMP
  // HLC reports this by checking every Net whose own initializer
  // value is a Select into a Variable with a non-static-array typespec --
  // scoped to a net's continuous initializer specifically, the exact
  // non-procedural context 'wire r29_w = r29_dyn[0]' exercises, not a general
  // walk of every non-procedural expression in the design.
  EXPECT_NE(findEvent(EventType::IllegalReferenceContext, "r29_dyn"), nullptr)
      << "a dynamic array element cannot be referenced outside a procedural block (IEEE 1800-2023 "
         "6.21)";
}

// --- row 30: non-integral operand in a size/sign cast (6.24.1) -------------

TEST_F(Chapter6ErrorRulesTest, Row30_NonIntegralOperandInSizeCastIsRejected) {
  // catalog row 30 | 6.24.1 | COMP
  // HLC reports this by checking every cast Operation in the
  // two-operand "size'(expr)" form (a leading size Constant plus the source
  // expression -- confirmed via hldb-dump this is how "8'(r30_r)" is
  // modeled), flagging a source operand that resolves to a real/shortreal
  // Variable.
  EXPECT_NE(findEvent(EventType::IllegalCastOperand, "r30_r"), nullptr)
      << "a size cast requires an integral operand (IEEE 1800-2023 6.24.1)";
}

TEST_F(Chapter6ErrorRulesTest, Row30_ZeroSizeInSizeCastIsRejected) {
  // catalog row 30 | 6.24.1 | COMP
  // IEEE 1800-2023 6.24.1: "It shall be an error if the size specified is zero
  // or negative." Scenario r30b_m:
  //   425: assign r30b_y = 0'(r30b_x);
  // The event names the size and points at the cast.
  EXPECT_NE(findEvent(EventType::IllegalCastSize, "0", 425, 19), nullptr)
      << "the size of a size cast must be positive (IEEE 1800-2023 6.24.1)";
}

// --- rows 31-32: bit-stream cast restrictions (6.24.3) ----------------------

TEST_F(Chapter6ErrorRulesTest, Row31_AssociativeArrayAsBitstreamCastDestinationIsRejected) {
  // catalog row 31 | 6.24.3 | COMP
  // HLC reports this by checking every Variable whose own initializer
  // is a one-operand "TYPE'(expr)" cast Operation, flagging one whose
  // destination typespec resolves (through any typedef indirection) to an
  // associative-array ArrayTypespec. Reports using the destination Variable's
  // own name (r31_d), matching this row's fixture shape ("r31_aa_t r31_d =
  // r31_aa_t'(r31_src);").
  EXPECT_NE(findEvent(EventType::IllegalBitstreamType, "r31_d"), nullptr)
      << "an associative array cannot be a bit-stream cast destination (IEEE 1800-2023 6.24.3)";
}

TEST_F(Chapter6ErrorRulesTest, Row32_BitstreamCastSizeMismatchIsRejected) {
  // catalog row 32 | 6.24.3 | COMP
  // Checked alongside row 31 above. HLC computes each side's fixed-size
  // bit-stream width (32/16/64/8 for the built-in integer atoms, the packed
  // width for logic/bit vectors, or the recursive sum of member widths for a
  // struct) and flags a mismatch when at least one side is an unpacked
  // struct/union --
  // catches 'int r32_b = int'(r32_s)' (24-bit unpacked struct source vs.
  // 32-bit int destination).
  EXPECT_NE(findEvent(EventType::BitstreamSizeMismatch, "r32_b"), nullptr)
      << "a fixed-size bit-stream cast cannot change size when either side is unpacked "
         "(IEEE 1800-2023 6.24.3)";
}

TEST_F(Chapter6ErrorRulesTest, Row32_BitstreamCastSizeMismatchInAssignmentIsRejected) {
  // catalog row 32 | 6.24.3 | COMP
  // IEEE 1800-2023 6.24.3: "If both source_t and dest_t are fixed-size types of
  // different sizes and either type is unpacked, then a cast generates a
  // compile-time error." Scenario r32b_m casts in a procedural assignment, not
  // in a declaration:
  //   436: r32b_u = r32b_u_t'(r32b_s);  16-bit unpacked struct, 24-bit unpacked array
  // The event names the cast as written and points at it.
  EXPECT_NE(findEvent(EventType::BitstreamSizeMismatch, "r32b_u_t'(r32b_s)", 436, 20), nullptr)
      << "a fixed-size bit-stream cast cannot change size when either side is unpacked "
         "(IEEE 1800-2023 6.24.3)";
}

// --- nettype used where a data type is required (6.6.7, 6.7) --------------
// Not catalog rows: scenarios ntdt_m and ntkw_m at the end of 6--error_rules.sv.

TEST_F(Chapter6ErrorRulesTest, NettypeUsedAsDataTypeIsRejected) {
  // 6.6.7, Annex A.2.1.3/A.2.2.1 | COMP
  // A nettype name declares a net (net_declaration, net_port_type); it is not
  // a data type. Each illegal use is reported at its type reference, with the
  // nettype's own declaration as a related position. "ntdt_net ntdt_ok;"
  // (line 300) is the legal form: a net of the nettype.
  EXPECT_NE(findEvent(EventType::NettypeUsedAsDataType, "ntdt_net", 301), nullptr)
      << "'var ntdt_net ntdt_v;' declares a variable, and a nettype is not a variable's data type "
         "(IEEE 1800-2023 6.6.7)";
  EXPECT_NE(findEvent(EventType::NettypeUsedAsDataType, "ntdt_net", 302), nullptr)
      << "a typedef names a data type, not a nettype (IEEE 1800-2023 6.6.7)";
  EXPECT_NE(findEvent(EventType::NettypeUsedAsDataType, "ntdt_net", 303), nullptr)
      << "a struct member is declared with a data type, not a nettype (IEEE 1800-2023 6.6.7)";
  EXPECT_NE(findEvent(EventType::NettypeUsedAsDataType, "ntdt_net", 304), nullptr)
      << "a subroutine argument is declared with a data type, not a nettype (IEEE 1800-2023 6.6.7)";
}

TEST_F(Chapter6ErrorRulesTest, NetTypeKeywordWithNettypeIsRejected) {
  // 6.7, Annex A.2.1.3/A.2.2.1 | COMP
  // net_type is followed by a data type (net_declaration, net_port_type); a
  // nettype is not one, and its nets are declared with the nettype name alone.
  // Reported at the nettype name after the keyword.
  EXPECT_NE(findEvent(EventType::NetTypeKeywordWithNettype, "ntdt_net", 310), nullptr)
      << "'input wire ntdt_net ntkw_p' puts a net type keyword before a nettype (IEEE 1800-2023 6.7)";
  EXPECT_NE(findEvent(EventType::NetTypeKeywordWithNettype, "ntdt_net", 311), nullptr)
      << "'wire ntdt_net ntkw_w;' puts a net type keyword before a nettype (IEEE 1800-2023 6.7)";
}

// --- row 18: hierarchical reference to a type identifier (6.18) ------------

TEST_F(Chapter6ErrorRulesTest, Row18_HierarchicalTypeReferenceIsRejected) {
  // catalog row 18 | 6.18 | PARSE
  // See 6--error_rules_inv3.sv: HLC's grammar does not accept an
  // instance-prefixed name in a data_type position at all, so the rule is
  // already enforced -- just as a syntax error rather than a semantic
  // IllegalHierTypeReference.
  EXPECT_NE(findEvent(EventType::ParseError, 134, 16), nullptr)
      << "a hierarchical reference to a type identifier is rejected (IEEE 1800-2023 6.18), "
         "currently as a syntax error rather than a dedicated diagnostic";
  // A type identifier cannot be named through an instance, so u.r18_data_t
  // names no visible type in r18_top.
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "r18_data_t", 134, 5), nullptr)
      << "r18_data_t is not a type visible in r18_top (IEEE 1800-2023 6.18)";
}

// --- row 25: statement precedes its variable's declaration (6.21) ---------

TEST_F(Chapter6ErrorRulesTest, Row25_StatementBeforeDeclarationIsRejected) {
  // catalog row 25 | 6.21 | COMP
  // Sec 6.21: "Variable declarations shall precede any statements within a
  // procedural block." 'int r25_x;' (line 217) follows 'r25_x = 1;'.
  EXPECT_NE(findEvent(EventType::MisplacedDeclaration, "begin", 217, 9), nullptr)
      << "a variable declaration must precede any statement in its block (IEEE 1800-2023 6.21)";
}

// IEEE 1800-2023 Sec 6.21: a variable declared with an initializer in a static task, function or
// procedural block needs an explicit static (or automatic) keyword, to show whether the
// initialization runs once or on every entry.
TEST_F(Chapter6ErrorRulesTest, StaticInitializerNeedsExplicitLifetime) {
  EXPECT_NE(findEvent(EventType::MissingLifetimeKeyword, "r31_d", 279, 14), nullptr);
}

// IEEE 1800-2023 Sec 6.20.2 (p.127): "A value parameter (parameter, localparam, or specparam) can only be set to
// an expression of literals, value parameters or local parameters, genvars, enumerated names, or a constant
// function of these. Package references are allowed. Hierarchical names are not allowed." Sec 11.2.1: the
// operands of a constant expression are constants, parameters, constant selects of parameters, constant
// function calls and constant system function calls only. A variable and a net are none of them.
TEST_F(Chapter6ErrorRulesTest, ParameterDefaultNamingAVariableIsRejected) {
  // Line 389: "parameter int pdef_p1 = pdef_v;"
  EXPECT_NE(findEvent(EventType::IllegalPropertyValue, 389, 27), nullptr)
      << "a parameter's default cannot be a variable (IEEE 1800-2023 6.20.2)";
}

TEST_F(Chapter6ErrorRulesTest, LocalparamDefaultNamingANetIsRejected) {
  // Line 390: "localparam int pdef_p2 = pdef_w;"
  EXPECT_NE(findEvent(EventType::IllegalPropertyValue, 390, 28), nullptr)
      << "a localparam's default cannot be a net (IEEE 1800-2023 6.20.2, 6.20.4)";
}

TEST_F(Chapter6ErrorRulesTest, ParameterDefaultNamingAStaticClassVariableIsRejected) {
  // Line 391: "parameter int pdef_p3 = pdef_k::pdef_sv;" -- only a class-scoped parameter is a constant (8.25).
  EXPECT_FALSE(findEvents(EventType::IllegalPropertyValue, 391).empty())
      << "a static class variable is not a constant expression (IEEE 1800-2023 6.20.2, 11.2.1)";
}

// The rule holds for every operand of the default, not only for a default that is a bare name.
TEST_F(Chapter6ErrorRulesTest, ParameterDefaultOperandNamingAVariableIsRejected) {
  // Line 399: "parameter int pdef_p4 = pdef_v + 1;"
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, "pdef_v", 399, 27), nullptr)
      << "an operand of a parameter's default cannot be a variable (IEEE 1800-2023 6.20.2, 11.2.1)";
}

// IEEE 1800-2023 Sec 11.2.1: the arguments of a constant function call are constant expressions.
TEST_F(Chapter6ErrorRulesTest, ParameterDefaultFunctionArgumentNamingANetIsRejected) {
  // Line 400: "localparam int pdef_p5 = pdef_f(pdef_w);"
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, "pdef_w", 400, 35), nullptr)
      << "a constant function's argument cannot be a net (IEEE 1800-2023 11.2.1, 13.4.3)";
}

// IEEE 1800-2023 Sec 6.20.2: "Hierarchical names are not allowed" in a parameter's value.
TEST_F(Chapter6ErrorRulesTest, VectorBoundWithXOrZIsRejected) {
  // Lines 452-453: "logic [1'bx:0] xzb_a;" and "logic [3:1'bz] xzb_b;"
  EXPECT_NE(findEvent(EventType::IllegalXZValue, "1'bx", 452, 10), nullptr)
      << "a vector bound cannot contain x bits (IEEE 1800-2023 6.9.1)";
  EXPECT_NE(findEvent(EventType::IllegalXZValue, "1'bz", 453, 12), nullptr)
      << "a vector bound cannot contain z bits (IEEE 1800-2023 6.9.1)";
}

TEST_F(Chapter6ErrorRulesTest, ParameterValueWithHierarchicalNameIsRejected) {
  // Line 446: "parameter int phier_p1 = phier_u.phier_v;" with "phier_sub phier_u();"
  EXPECT_NE(findEvent(EventType::IllegalHierReference, "phier_u.phier_v", 446, 28), nullptr)
      << "a parameter's value cannot be a hierarchical name (IEEE 1800-2023 6.20.2)";
  // Line 447: "parameter int phier_p2 = phier_u.phier_v + 1;"
  EXPECT_NE(findEvent(EventType::IllegalHierReference, "phier_u.phier_v", 447, 28), nullptr)
      << "an operand of a parameter's value cannot be a hierarchical name (IEEE 1800-2023 6.20.2)";
}

// IEEE 1800-2023 Sec 6.20.3 (p.128): "A parameter constant can also specify a data type, allowing modules,
// interfaces, or programs to have ports and data objects whose type is set for each instance." The value of a
// type parameter is a data type; a net, a variable or a value parameter is not one.
TEST_F(Chapter6ErrorRulesTest, TypeParameterDefaultNamingAValueIsRejected) {
  // Lines 401-403: "parameter type pdef_t1 = pdef_v;", "... pdef_t2 = pdef_w;", "... pdef_t3 = PDEF_Q;"
  EXPECT_NE(findEvent(EventType::IllegalTypeParameterDefault, "pdef_v", 401, 28), nullptr)
      << "a variable is not a data type (IEEE 1800-2023 6.20.3)";
  EXPECT_NE(findEvent(EventType::IllegalTypeParameterDefault, "pdef_w", 402, 28), nullptr)
      << "a net is not a data type (IEEE 1800-2023 6.20.3)";
  EXPECT_NE(findEvent(EventType::IllegalTypeParameterDefault, "PDEF_Q", 403, 28), nullptr)
      << "a value parameter is not a data type (IEEE 1800-2023 6.20.3)";
}

// The default of pdef_t4 (line 404) names the enum typedef pdef_e: it is bound to that type.
TEST_F(Chapter6ErrorRulesTest, TypeParameterDefaultNamingATypeIsBound) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("pdef_m", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  const hldb::TypeParameter *const t4 = hldb::findByName<hldb::TypeParameter>("pdef_t4", module->getParameters());
  ASSERT_NE(t4, nullptr) << "type parameter pdef_t4 not found";
  ASSERT_NE(t4->getExpr(), nullptr) << "pdef_t4 has a default";
  const hldb::Typespec *const ts = t4->getExpr()->getActual();
  ASSERT_NE(ts, nullptr) << "pdef_t4's default is bound";
  EXPECT_NE(ts->getAnyType(), hldb::AnyType::UnsupportedTypespec) << "pdef_e is a declared type";
  EXPECT_EQ(ts->getName(), std::string_view("pdef_e"));
}

TEST_F(Chapter6ErrorRulesTest, LegalParameterDefaultsNameConstants) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("pdef_m", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  // Each default that names something is bound to a parameter or an enumerated name, never to a net or variable.
  for (const std::string_view name : {"pdef_ok1", "pdef_ok3"}) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << name;
    EXPECT_NE(hldb::getActual<hldb::Parameter>(parameter->getExpr()), nullptr)
        << name << ": a localparam or a package constant (IEEE 1800-2023 6.20.2)";
  }
  const hldb::Parameter *const ok4 = hldb::findByName<hldb::Parameter>("pdef_ok4", module->getParameters());
  ASSERT_NE(ok4, nullptr);
  EXPECT_NE(hldb::getActual<hldb::EnumConst>(ok4->getExpr()), nullptr)
      << "pdef_ok4: an enumerated name (IEEE 1800-2023 6.20.2)";
  // The other defaults are built from their expressions: an operation of parameters and a constant function call.
  const hldb::Parameter *const ok2 = hldb::findByName<hldb::Parameter>("pdef_ok2", module->getParameters());
  ASSERT_NE(ok2, nullptr);
  ASSERT_NE(ok2->getExpr(), nullptr);
  EXPECT_EQ(ok2->getExpr()->getAnyType(), hldb::AnyType::Operation)
      << "pdef_ok2: an expression of a parameter and a literal (IEEE 1800-2023 6.20.2)";
  const hldb::Parameter *const ok5 = hldb::findByName<hldb::Parameter>("pdef_ok5", module->getParameters());
  ASSERT_NE(ok5, nullptr);
  ASSERT_NE(ok5->getExpr(), nullptr);
  EXPECT_EQ(ok5->getExpr()->getAnyType(), hldb::AnyType::FuncCall)
      << "pdef_ok5: a constant function call (IEEE 1800-2023 6.20.2, 13.4.3)";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
