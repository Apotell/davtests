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

// Tests for the IEEE 1800-2023 Clause 19 (Functional coverage) error scenarios
// catalogued in sv_error_catalog_Latest.xlsx (rows 672, 680, 682, 684, 685,
// 688, 694, 696, 705, 706, 707, 711, 713, 719, 720, 721, 722, 723, 725, 726,
// 728).
//
// The tests without a row number cover rules of 19.4, 19.5 and 19.6 that the
// catalogue does not list.
//
// Scope, fixture layout and test shapes follow the Clause 3 file in this same
// suite; see hlc/ErrorCatalog/chapter-3 for the rationale.
//
// Behaviour observed while writing this file (hlc.exe -d db over the fixture):
// all modules compile. Row 720's procedural option assignment raises two
// syntax errors on its own line, but that is NOT enforcement of the rule -- a
// control fixture assigning a legal procedural option (ci.option.at_least = 2,
// which 19.7 expressly permits after instantiation) is rejected identically.
// The syntax errors are a parser gap covering every procedural option
// assignment, legal or not, so asserting them would lock in the wrong
// behaviour. The parser recovers locally and every module after it still
// compiles. The same parser gap affects rows 680, 711, 721 and 725, each of
// which places a hierarchical "<name>.option...."/"<name>::type_option...."
// assignment directly as a covergroup_item -- HLC's grammar currently rejects
// that shape with a syntax error rather than reaching semantic analysis at
// all, so those rows are asserted (and skipped) against their own catalogued
// COMP/LINT event code, not against the parser gap.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/array_typespec.h>
#include <hldb/constant.h>
#include <hldb/cover_bin.h>
#include <hldb/cover_cross.h>
#include <hldb/cover_group.h>
#include <hldb/cover_point.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/task_func.h>
#include <hldb/tf_call.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/typespec.h>
#include <hldb/typespec_member.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class Chapter19ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "19--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The standard requires an error, not a particular one.
  bool hasErrorAt(uint32_t line, std::initializer_list<uint32_t> types) {
    return std::any_of(types.begin(), types.end(),
                       [this, line](uint32_t type) { return findEvent(type, line) != nullptr; });
  }

  bool hasCoverpointTypeErrorAt(uint32_t line) {
    return hasErrorAt(line, {EventType::IncompatibleTypes, EventType::IllegalExpressionContext,
                             EventType::IllegalReferenceContext, EventType::IllegalBins});
  }

  bool hasDuplicateLabelErrorAt(uint32_t line) {
    return hasErrorAt(line, {EventType::DuplicateDeclaration, EventType::MultiplyDefinedVariable,
                             EventType::MultiplyDefinedCovergroup});
  }

  // A name or a call that its context does not allow.
  bool hasReferenceErrorAt(uint32_t line) {
    return hasErrorAt(line, {EventType::IllegalExpressionContext, EventType::IllegalReferenceContext,
                             EventType::NotAConstantExpression, EventType::IllegalConstantFunction,
                             EventType::UndefinedVariable, EventType::UndefinedUserFunction});
  }

  bool hasInitializerErrorAt(uint32_t line) {
    return hasErrorAt(line, {EventType::AssignmentToConst, EventType::IllegalConstruction,
                             EventType::IllegalExpressionContext, EventType::IllegalReferenceContext});
  }

  bool hasBinErrorAt(uint32_t line) {
    return hasErrorAt(line, {EventType::IllegalBins, EventType::IllegalExpressionContext, EventType::IncompatibleTypes,
                             EventType::IllegalReferenceContext, EventType::IllegalWithClause});
  }

  bool hasOptionErrorAt(uint32_t line) {
    return hasErrorAt(line,
                      {EventType::IllegalOption, EventType::ValueOutOfRange, EventType::NotAConstantExpression,
                       EventType::IllegalExpressionContext, EventType::DuplicateDeclaration, EventType::ParseError});
  }

  bool hasCovergroupAssignmentErrorAt(uint32_t line) {
    for (const uint32_t type :
         {EventType::IllegalAssignmentLhs, EventType::IllegalAssignmentTarget, EventType::AssignmentToConst,
          EventType::IllegalConstruction, EventType::IllegalMemberAccess, EventType::IllegalReferenceContext}) {
      if (findEvent(type, line) != nullptr) return true;
    }
    return false;
  }
};

// --- row 672: covergroup new() must supply every non-defaulted actual (19.3) ---

TEST_F(Chapter19ErrorRulesTest, Row672_CovergroupNewMustSupplyEveryNonDefaultedActual) {
  // catalog row 672 | 19.3 | COMP
  // When a covergroup specifies a list of formal arguments, its instances
  // shall provide to the new operator all the actual arguments that are not
  // defaulted. r672_cg takes (int a, int b), neither defaulted, but
  // "r672_cg ci = new(1);" on line 16 supplies only one actual; it is reported
  // at the new() call (column 16).
  EXPECT_NE(findEvent(EventType::MissingArgument, "b", 16, 16), nullptr)
      << "a covergroup new() call must supply every non-defaulted formal argument (IEEE 1800-2023 19.3)";
}

// --- row 680: a coverpoint name has limited visibility (19.5) ---------------

TEST_F(Chapter19ErrorRulesTest, Row680_CoverpointNameNotUsableForOptionAssignment) {
  // catalog row 680 | 19.5 | COMP
  // A coverpoint name may be referenced only in the coverpoint list of a
  // cross, in a hierarchical name prefixed by a covergroup variable, or
  // after ::. "r680_e.option.weight = 2;" on line 29, inside the covergroup
  // body, uses the coverpoint name r680_e in none of those positions.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.5 restricts a coverpoint name to "
                  "a cross's coverpoint list, a covergroup-variable-prefixed hierarchical name, or "
                  "after ::. HLC's grammar also currently rejects this hierarchical-option-"
                  "assignment shape as a covergroup_item with a syntax error before reaching "
                  "semantic analysis";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r680_e", 29, 5), nullptr)
      << "a coverpoint name has limited visibility and cannot be used this way (IEEE 1800-2023 19.5)";
}

TEST_F(Chapter19ErrorRulesTest, Row680_CoverpointPrefixedOptionIsASyntaxError) {
  // coverage_option (A.2.11) is 'option.member = expression' or
  // 'type_option.member = expression'; a coverpoint name prefix, as in
  // 'r680_e.option.weight = 2;' on line 29, has no production in a
  // covergroup body.
  EXPECT_NE(findEvent(EventType::ParseError, 29, 10), nullptr)
      << "the construct has no production in the formal syntax (IEEE 1800-2023 Annex A)";
}

// --- row 682: covergroup_expression constants must be class members (19.5) -

TEST_F(Chapter19ErrorRulesTest, Row682_CovergroupExpressionConstantMustBeEnclosingClassMember) {
  // catalog row 682 | 19.5 | LINT
  // Global and instance constants referenced from a covergroup_expression
  // shall be members of the enclosing class. r682_cv's bin range on line 44
  // references "o.lim", an instance constant of r682_Other, not of the
  // enclosing class r682_C.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.5 requires a covergroup_expression "
                  "constant to be a member of the enclosing class";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "lim", 44, 35), nullptr)
      << "a constant used in a covergroup_expression must be a member of the enclosing class (IEEE 1800-2023 19.5)";
}

// --- row 684: covergroup_expression functions cannot have ref/output/inout args (19.5) ---

TEST_F(Chapter19ErrorRulesTest, Row684_CovergroupExpressionFunctionCannotHaveRefArgument) {
  // catalog row 684 | 19.5 | LINT
  // Functions participating in a covergroup_expression shall not contain
  // output, inout, or ref arguments (const ref is allowed). r684_f takes
  // "ref int r" and is called from a bins expression on line 57.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r684_f", 57, 33), nullptr)
      << "a function used in a covergroup_expression cannot have a ref/output/inout argument (IEEE 1800-2023 19.5)";
}

// --- row 685: covergroup_expression functions must be side-effect free (19.5) ---

TEST_F(Chapter19ErrorRulesTest, Row685_CovergroupExpressionFunctionMustHaveNoSideEffects) {
  // catalog row 685 | 19.5 | LINT
  // Functions participating in a covergroup_expression shall be automatic
  // (or preserve no state information) and have no side effects. r685_f
  // increments a static local "cnt" and is called from a bins expression on
  // line 69.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.5 requires a covergroup_expression "
                  "function to have no side effects";
  EXPECT_NE(findEvent(EventType::IllegalSideEffect, "r685_f", 69, 33), nullptr)
      << "a function used in a covergroup_expression must have no side effects (IEEE 1800-2023 19.5)";
}

// --- row 688: real coverpoints need explicit bins (19.5) --------------------

TEST_F(Chapter19ErrorRulesTest, Row688_RealCoverpointWithoutExplicitBinsIsRejected) {
  // catalog row 688 | 19.5 | COMP
  // Bins are not automatically created for coverpoints of real expressions, so
  // a real coverpoint shall specify at least one explicit bins construct.
  // cpr on line 81 covers the real r with no bins at all.
  EXPECT_NE(findEvent(EventType::IllegalBins, "cpr", 81, 5), nullptr)
      << "a real coverpoint needs an explicit bins construct (IEEE 1800-2023 19.5)";
}

// --- row 694: only the enclosing coverpoint's own name may replace a covergroup_range_list (19.5.1.1) ---

TEST_F(Chapter19ErrorRulesTest, Row694_OnlyEnclosingCoverpointNameAllowedAsRangeList) {
  // catalog row 694 | 19.5.1.1 | COMP
  // When a coverpoint name is used in place of the covergroup_range_list of
  // a bin, only the name of the coverpoint containing the bin being defined
  // shall be allowed. r694_b's own bin on line 94 uses "r694_a", naming the
  // other coverpoint instead of the enclosing one (r694_b).
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.5.1.1 only permits the enclosing "
                  "coverpoint's own name to replace a covergroup_range_list";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r694_a", 94, 39), nullptr)
      << "only the enclosing coverpoint's own name may replace a covergroup_range_list (IEEE 1800-2023 19.5.1.1)";
}

// --- row 696: identifiers declared inside a covergroup are not visible in a set_covergroup_expression (19.5.1.2) ---

TEST_F(Chapter19ErrorRulesTest, Row696_CoverpointIdentifierNotVisibleInSetExpression) {
  // catalog row 696 | 19.5.1.2 | COMP
  // Identifiers declared within the covergroup (such as coverpoint
  // identifiers and bin identifiers) are not visible in a
  // set_covergroup_expression. r696_b's bin set expression on line 106 uses
  // r696_a, the other coverpoint's own label.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.5.1.2 hides identifiers declared "
                  "within the covergroup from a set_covergroup_expression";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r696_a", 106, 39), nullptr)
      << "a coverpoint identifier is not visible in a set_covergroup_expression (IEEE 1800-2023 19.5.1.2)";
}

// --- row 705: signed negative bin against an unsigned coverpoint (19.5.7) ---

TEST_F(Chapter19ErrorRulesTest, Row705_NegativeBinValueAgainstUnsignedCoverpointIsWarned) {
  // catalog row 705 | 19.5.7 | COMP
  // "An implementation shall issue a warning if the effective type of the
  // coverpoint expression is unsigned and a bins expression b is signed with a
  // negative value"; the offending element does not participate in the bins
  // values. p1 is a 3-bit unsigned covering 0..7 and bin b2 on line 119 lists
  // -1. Note this is one of the few catalog rows the standard states as a
  // warning rather than an error, and the value is dropped, not rejected.
  EXPECT_NE(findEvent(EventType::UnmatchableBinValue, "b2", 119, 32), nullptr)
      << "a negative bin value cannot match an unsigned coverpoint (IEEE 1800-2023 19.5.7)";
}

// --- row 706: a bin value that does not fit the coverpoint's effective type (19.5.7) ---

TEST_F(Chapter19ErrorRulesTest, Row706_BinValueNotEqualUnderCoverpointTypeWarns) {
  // catalog row 706 | 19.5.7 | COMP
  // An implementation shall issue a warning if assigning a bins expression b
  // to a variable of the effective type of the coverpoint expression would
  // yield a value that is not equal to b under normal == comparison rules
  // (i.e., the bin value does not fit the coverpoint type). r706_g1's
  // coverpoint p1 is bit [2:0] (0..7); bin b1 on line 131 includes [6:10],
  // which does not fit.
  EXPECT_NE(findEvent(EventType::UnmatchableBinValue, "b1", 131, 45), nullptr)
      << "a bin value that does not fit the coverpoint's effective type must be warned about (IEEE 1800-2023 19.5.7)";
}

// --- row 707: a non-wildcard bin value with x/z bits (19.5.7) ---------------

TEST_F(Chapter19ErrorRulesTest, Row707_NonWildcardBinValueWithXZBitsWarns) {
  // catalog row 707 | 19.5.7 | COMP
  // An implementation shall issue a warning if a bins expression b yields a
  // value with any x or z bits (this rule does not apply to wildcard bins).
  // r707_g1's bin bx on line 142 is a plain (non-wildcard) bin set to
  // 4'b10x1.
  EXPECT_NE(findEvent(EventType::UnmatchableBinValue, "bx", 142, 31), nullptr)
      << "a non-wildcard bin value with x/z bits must be warned about (IEEE 1800-2023 19.5.7)";
}

// --- row 711: a cross name has limited visibility (19.6) --------------------

TEST_F(Chapter19ErrorRulesTest, Row711_CrossNameNotUsableForOptionAssignment) {
  // catalog row 711 | 19.6 | COMP
  // A cross name may be referenced only in a hierarchical name prefixed by a
  // covergroup variable, or after ::. "r711_crs.option.weight = 2;" on line
  // 157, inside the covergroup body, uses the cross name r711_crs in
  // neither position.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.6 restricts a cross name to a "
                  "covergroup-variable-prefixed hierarchical name or after ::. HLC's grammar also "
                  "currently rejects this hierarchical-option-assignment shape as a "
                  "covergroup_item with a syntax error before reaching semantic analysis";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r711_crs", 157, 5), nullptr)
      << "a cross name has limited visibility and cannot be used this way (IEEE 1800-2023 19.6)";
}

TEST_F(Chapter19ErrorRulesTest, Row711_CrossPrefixedOptionIsASyntaxError) {
  // coverage_option (A.2.11) has no cross-name prefix, so
  // 'r711_crs.option.weight = 2;' on line 157 has no production in a
  // covergroup body.
  EXPECT_NE(findEvent(EventType::ParseError, 157, 12), nullptr)
      << "the construct has no production in the formal syntax (IEEE 1800-2023 Annex A)";
}

// --- row 713: only the enclosing cross's own identifier may be used as a select_expression (19.6.1.2) ---

TEST_F(Chapter19ErrorRulesTest, Row713_OnlyEnclosingCrossIdentifierAllowedAsSelectExpression) {
  // catalog row 713 | 19.6.1.2 | COMP
  // When a cross_identifier is used as a select_expression, only the
  // cross_identifier of the enclosing cross may be used. r713_Y's own bin
  // select expression on line 172 references r713_X, the other cross's
  // identifier.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.6.1.2 only permits the enclosing "
                  "cross's own identifier to be used as a select_expression";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r713_X", 172, 47), nullptr)
      << "only the enclosing cross's own identifier may be used as a select_expression (IEEE 1800-2023 19.6.1.2)";
}

// --- row 719: option.weight must be non-negative (19.7) ---------------------

TEST_F(Chapter19ErrorRulesTest, Row719_OptionWeightMustBeNonNegative) {
  // catalog row 719 | 19.7 | COMP
  // The weight specified for option.weight (and type_option.weight) shall be
  // a non-negative integral value. r719_cg on line 182 sets
  // "option.weight = -1;".
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.7 requires option.weight to be a "
                  "non-negative integral value";
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "r719_cg", 182, 14), nullptr)
      << "option.weight must be a non-negative integral value (IEEE 1800-2023 19.7)";
}

// --- row 720: per_instance is definition-only (19.7) ------------------------

TEST_F(Chapter19ErrorRulesTest, Row720_ProceduralPerInstanceAssignmentIsRejected) {
  // catalog row 720 | 19.7 | COMP
  // per_instance and get_inst_coverage can only be set in the covergroup
  // definition; unlike the other options they cannot be assigned procedurally
  // after instantiation. Line 199 assigns per_instance on the instance ci.
  //
  // HLC currently reports two syntax errors on that line, but they are not the
  // required diagnostic: the same errors appear for ci.option.at_least = 2,
  // which 19.7 expressly allows procedurally. The parser cannot handle any
  // procedural option assignment, so asserting ParseError here would lock
  // in a gap that rejects legal code. The rule needs a real check once the
  // grammar accepts the construct.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.7 allows per_instance and "
                  "get_inst_coverage to be set only in the covergroup definition. HLC cannot parse "
                  "any procedural option assignment today -- including the legal ones -- so the "
                  "syntax errors on this line are a parser gap, not this rule";
  EXPECT_NE(findEvent(EventType::IllegalOption, "per_instance", 199, 11), nullptr)
      << "per_instance may only be set in the covergroup definition (IEEE 1800-2023 19.7)";
}

// --- row 721: auto_bin_max/detect_overlap/cross_retain_auto_bins are definition-only (19.7) ---

TEST_F(Chapter19ErrorRulesTest, Row721_AutoBinMaxOnlySettableInDefinition) {
  // catalog row 721 | 19.7 | COMP
  // The auto_bin_max, detect_overlap, and cross_retain_auto_bins options can
  // only be set in the covergroup or coverpoint definition, not assigned
  // procedurally. r721_m assigns "ci.r721_a.option.auto_bin_max = 128;" on
  // line 213, in an initial block after instantiation.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.7 allows auto_bin_max to be set "
                  "only in the covergroup/coverpoint definition. HLC's grammar also currently "
                  "rejects this hierarchical-option-assignment shape as a syntax error before "
                  "reaching semantic analysis";
  EXPECT_NE(findEvent(EventType::IllegalOption, "auto_bin_max", 213, 28), nullptr)
      << "auto_bin_max can only be set in the covergroup/coverpoint definition, not procedurally (IEEE 1800-2023 19.7)";
}

// --- row 722: each instance option is restricted to its own Table 19-2 syntactic level (19.7) ---

TEST_F(Chapter19ErrorRulesTest, Row722_NameOptionNotAllowedAtCoverpointLevel) {
  // catalog row 722 | 19.7 | COMP
  // Each instance coverage option may only be specified at the syntactic
  // levels permitted by Table 19-2; "name" is allowed only at the
  // covergroup level. r722_ca sets "option.name = "cp";" on line 224, at the
  // coverpoint level.
  EXPECT_NE(findEvent(EventType::IllegalOption, "name", 224, 29), nullptr)
      << "the name option is not permitted at the coverpoint syntactic level (IEEE 1800-2023 19.7, Table 19-2)";
}

// --- row 723: detect_overlap (19.7) -----------------------------------------

TEST_F(Chapter19ErrorRulesTest, Row723_OverlappingBinsAreWarnedWhenDetectOverlapIsSet) {
  // catalog row 723 | 19.7 | COMP
  // "When true, a warning is issued if there is an overlap between the range
  // list or transition list of two bins of a coverpoint." The option is turned
  // on for this coverpoint on line 238; b1 covers 0..10 and b2 on line 240
  // covers 5..20, so 5..10 is in both. The warning is conditional on the
  // option -- with detect_overlap left at its default the same two bins must
  // stay silent.
  EXPECT_NE(findEvent(EventType::OverlappingBins, "b2", 240, 7), nullptr)
      << "overlapping bins must be warned when detect_overlap is set (IEEE 1800-2023 19.7)";
}

// --- row 725: strobe/real_interval type options are definition-only (19.7.1) ---

TEST_F(Chapter19ErrorRulesTest, Row725_StrobeOnlySettableInCovergroupDefinition) {
  // catalog row 725 | 19.7.1 | COMP
  // The strobe and real_interval type options can only be set in the
  // covergroup definition, not assigned procedurally. r725_m assigns
  // "r725_cg::type_option.strobe = 1;" on line 254, in an initial block.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.7.1 allows strobe to be set only "
                  "in the covergroup definition. HLC's grammar also currently rejects this "
                  "type_option-assignment shape as a syntax error before reaching semantic "
                  "analysis";
  EXPECT_NE(findEvent(EventType::IllegalOption, "strobe", 254, 32), nullptr)
      << "strobe can only be set in the covergroup definition, not procedurally (IEEE 1800-2023 19.7.1)";
}

// --- row 726: each type option is restricted to its own Table 19-4 syntactic level (19.7.1) ---

TEST_F(Chapter19ErrorRulesTest, Row726_RealIntervalNotAllowedInCross) {
  // catalog row 726 | 19.7.1 | COMP
  // Each covergroup type option may only be specified at the syntactic
  // levels permitted by Table 19-4; real_interval is not allowed in a cross.
  // r726_x sets "type_option.real_interval = 0.5;" on line 266, at the cross
  // level.
  EXPECT_NE(findEvent(EventType::IllegalOption, "real_interval", 266, 38), nullptr)
      << "real_interval is not a permitted type option at the cross syntactic level (IEEE 1800-2023 19.7.1, Table "
         "19-4)";
}

// --- row 728: an overridden sample() formal is usable only in a coverpoint or guard expression (19.8.1) ---

TEST_F(Chapter19ErrorRulesTest, Row728_SampleFormalUsableOnlyInCoverpointOrGuard) {
  // catalog row 728 | 19.8.1 | COMP
  // It shall be an error to use a formal argument of an overridden sample
  // method in any context other than a coverpoint or a conditional guard
  // expression. r728_C1's sample formal "b" is used directly in
  // "option.per_instance = b;" on line 276, neither position.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.8.1 restricts an overridden "
                  "sample() formal argument to a coverpoint or a conditional guard expression";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "b", 276, 27), nullptr)
      << "an overridden sample() formal is usable only in a coverpoint or guard expression (IEEE 1800-2023 19.8.1)";
}

// --- 19.4: embedded covergroups ---------------------------------------------

// "The covergroup variable shall not be assigned outside the new() method of
// the parent class." The method reset() assigns it on line 291.
TEST_F(Chapter19ErrorRulesTest, EmbeddedCovergroupAssignedInAnotherMethodIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.4 allows 'cg_assign = new;' only in the "
                  "new() method of the class, but the same statement in another method is accepted";
  EXPECT_TRUE(hasCovergroupAssignmentErrorAt(291))
      << "a covergroup variable cannot be assigned in a method other than new() (IEEE 1800-2023 19.4)";
}

// 'initial obj.cg_assign = null;' on line 296 assigns it from a module.
TEST_F(Chapter19ErrorRulesTest, EmbeddedCovergroupAssignedOutsideTheClassIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.4 allows a covergroup variable to be "
                  "assigned only in the new() method of its class, but 'initial obj.cg_assign = null;' in a "
                  "module is accepted";
  EXPECT_TRUE(hasCovergroupAssignmentErrorAt(296))
      << "a covergroup variable cannot be assigned outside its class (IEEE 1800-2023 19.4)";
}

// A derived covergroup "shall not define a new coverage model for class
// properties that are local to the base class". secret, covered on line
// 311, is local to embedded_base.
TEST_F(Chapter19ErrorRulesTest, DerivedCovergroupCoveringLocalBasePropertyIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'covergroup extends cg_base;' is a syntax error, so a "
                  "coverpoint of a local property of the base class is not checked (IEEE 1800-2023 19.4)";
  EXPECT_TRUE((findEvent(EventType::IllegalMemberAccess, 311) != nullptr) ||
              (findEvent(EventType::IllegalReferenceContext, 311) != nullptr) ||
              (findEvent(EventType::IllegalExpressionContext, 311) != nullptr))
      << "a derived covergroup cannot cover a local property of the base class (IEEE 1800-2023 19.4)";
}

// --- 19.5: coverpoint data types ---------------------------------------------

// "If a data type is specified, then a cover_point_identifier shall also be
// specified." 'bit [3:0] coverpoint v;' on line 422 has no label.
TEST_F(Chapter19ErrorRulesTest, CoverpointTypeWithoutLabelIsASyntaxError) {
  EXPECT_TRUE((findEvent(EventType::ReservedKeyword, 422, 14) != nullptr) ||
              (findEvent(EventType::ParseError, 422, 14) != nullptr))
      << "a coverpoint with a data type needs a label (IEEE 1800-2023 19.5)";
}

// 'real cp_real : coverpoint r;' on line 327: the explicit form of row 688.
TEST_F(Chapter19ErrorRulesTest, RealTypedCoverpointWithoutBinsIsRejected) {
  EXPECT_NE(findEvent(EventType::IllegalBins, "cp_real", 327, 10), nullptr)
      << "a real coverpoint needs an explicit bins construct (IEEE 1800-2023 19.5)";
}

// "The data type shall be an integral or real type."
TEST_F(Chapter19ErrorRulesTest, StringTypedCoverpointIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.5 requires the data type of a coverpoint to be "
                  "integral or real, but 'string cp_string : coverpoint s;' is accepted";
  EXPECT_TRUE(hasCoverpointTypeErrorAt(324)) << "a coverpoint cannot have the type string (IEEE 1800-2023 19.5)";
}

TEST_F(Chapter19ErrorRulesTest, CoverpointWithInferredStringTypeIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.5 requires the data type of a coverpoint to be "
                  "integral or real, but 'cp_inferred : coverpoint s;' with a string s is accepted";
  EXPECT_TRUE(hasCoverpointTypeErrorAt(325))
      << "a coverpoint cannot have the inferred type string (IEEE 1800-2023 19.5)";
}

// "If a data type is specified, then the coverpoint expression shall be
// assignment compatible with the data type."
TEST_F(Chapter19ErrorRulesTest, CoverpointExpressionMustBeAssignmentCompatible) {
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 19.5 requires the expression to be assignment "
                  "compatible with the data type, but 'int cp_compat : coverpoint s;' with a string s is accepted";
  EXPECT_TRUE(hasCoverpointTypeErrorAt(326))
      << "a string is not assignment compatible with an int coverpoint (IEEE 1800-2023 19.5)";
}

// --- 19.5: coverpoint labels -------------------------------------------------

// The LRM example marks 'x: coverpoint y;' after 'coverpoint x;' as "INVALID:
// coverpoint label "x" already exists".
TEST_F(Chapter19ErrorRulesTest, CoverpointLabelRepeatingImplicitNameIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'coverpoint x;' creates the coverpoint x, so 'x : coverpoint y;' "
                  "in the same covergroup redeclares it, but it is accepted (IEEE 1800-2023 19.5)";
  EXPECT_TRUE(hasDuplicateLabelErrorAt(338)) << "the coverpoint label x already exists (IEEE 1800-2023 19.5)";
}

// 'b: cross y, x;' after 'b: coverpoint y;' is "INVALID: coverpoint label "b"
// already exists".
TEST_F(Chapter19ErrorRulesTest, CrossLabelRepeatingCoverpointLabelIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'b : cross x, y;' after 'b : coverpoint y;' in the same covergroup "
                  "redeclares b, but it is accepted (IEEE 1800-2023 19.5)";
  EXPECT_TRUE(hasDuplicateLabelErrorAt(340)) << "the coverpoint label b already exists (IEEE 1800-2023 19.5)";
}

// An identifier can refer to a coverpoint only in a cross, in a hierarchical
// name or after '::'.
TEST_F(Chapter19ErrorRulesTest, CoverpointNameUsedAsExpressionIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; in 'cp_bad : coverpoint only_point;' the name only_point, which is "
                  "only a coverpoint, is accepted as an expression (IEEE 1800-2023 19.5)";
  EXPECT_TRUE(hasReferenceErrorAt(350)) << "a coverpoint name is not a value (IEEE 1800-2023 19.5)";
}

// --- 19.5: covergroup_expression ---------------------------------------------

// "Functions shall not contain output, inout, or ref arguments (const ref is
// allowed)."
TEST_F(Chapter19ErrorRulesTest, FunctionWithOutputArgumentInBinIsRejected) {
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "f_output", 367, 27), nullptr)
      << "a function with an output argument cannot be used in a covergroup_expression (IEEE 1800-2023 19.5)";
}

TEST_F(Chapter19ErrorRulesTest, FunctionWithInoutArgumentInBinIsRejected) {
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "f_inout", 368, 26), nullptr)
      << "a function with an inout argument cannot be used in a covergroup_expression (IEEE 1800-2023 19.5)";
}

// The bin of a coverpoint, in the module and the covergroup given by name.
static const hldb::CoverBin *getBin(const hldb::Design *design, std::string_view module, std::string_view cg,
                                    std::string_view cp, std::string_view bin) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>(module, design->getAllModules());
  if (mod == nullptr) return nullptr;
  const hldb::CoverGroup *const group = hldb::findByName<hldb::CoverGroup>(cg, mod->getCoverGroups());
  if (group == nullptr) return nullptr;
  const hldb::CoverPoint *const point = hldb::findByName<hldb::CoverPoint>(cp, group->getStmts());
  return (point == nullptr) ? nullptr : hldb::findByName<hldb::CoverBin>(bin, point->getStmts());
}

TEST_F(Chapter19ErrorRulesTest, FunctionWithConstRefArgumentInBinIsAllowed) {
  GTEST_SKIP() << "known gap: a function with a const ref argument, which IEEE 1800-2023 19.5 allows in a "
                  "covergroup_expression, is rejected like one with a ref argument: "
                  "'bins b_const_ref = {[0:f_const_ref(by_value)]};'";
  const hldb::CoverBin *const bin = getBin(m_design, "point_values_m", "cg_values", "cp_values", "b_const_ref");
  ASSERT_NE(bin, nullptr);
  const hldb::Operation *const list = bin->getValue<hldb::Operation>();
  ASSERT_NE(list, nullptr);
  ASSERT_NE(list->getOperands(), nullptr);
  ASSERT_EQ(list->getOperands()->size(), 1u);
  const hldb::Range *const range = any_cast<hldb::Range>(list->getOperands()->front());
  ASSERT_NE(range, nullptr);
  const hldb::TFCall *const call = range->getRightExpr<hldb::TFCall>();
  ASSERT_NE(call, nullptr);
  ASSERT_NE(call->getTaskFunc(), nullptr);
  EXPECT_EQ(call->getTaskFunc()->getName(), std::string_view("f_const_ref"));
  EXPECT_TRUE(findEvents(EventType::IllegalExpressionContext, 366).empty())
      << "a const ref argument is allowed (IEEE 1800-2023 19.5)";
}

// "Only constant expressions ..., global and instance constants ..., or non-ref
// arguments to the covergroup are allowed to be used as variables in a
// covergroup_expression."
TEST_F(Chapter19ErrorRulesTest, VariableInBinIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins b_variable = {[0:global_var]};' uses a module variable that is "
                  "not constant, but it is accepted (IEEE 1800-2023 19.5)";
  EXPECT_TRUE(hasReferenceErrorAt(364)) << "a bin cannot use a variable (IEEE 1800-2023 19.5)";
}

TEST_F(Chapter19ErrorRulesTest, RefFormalInBinIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins b_ref = {[0:by_ref]};' uses a ref argument of the covergroup, "
                  "but it is accepted (IEEE 1800-2023 19.5)";
  EXPECT_TRUE(hasReferenceErrorAt(365)) << "a bin cannot use a ref argument (IEEE 1800-2023 19.5)";
}

// "Functions shall not reference non-constant variables outside the local scope
// of the function."
TEST_F(Chapter19ErrorRulesTest, FunctionReadingOuterVariableInBinIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins b_global = {[0:f_global(by_value)]};' calls a function that "
                  "reads a module variable, but it is accepted (IEEE 1800-2023 19.5)";
  EXPECT_TRUE(hasReferenceErrorAt(369))
      << "a function in a bin cannot read a variable outside its scope (IEEE 1800-2023 19.5)";
}

// "System function calls are restricted to constant system function calls (see
// 11.2.1)."
TEST_F(Chapter19ErrorRulesTest, NonConstantSystemFunctionInBinIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins b_system = {[0:$urandom]};' calls a system function that is not "
                  "constant, but it is accepted (IEEE 1800-2023 19.5)";
  EXPECT_TRUE(hasReferenceErrorAt(370)) << "$urandom is not a constant system function (IEEE 1800-2023 19.5)";
}

// "A default bin cannot be explicitly ignored (see 19.5.5)."
TEST_F(Chapter19ErrorRulesTest, IgnoredDefaultBinIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'ignore_bins b_default = default;' is accepted (IEEE 1800-2023 19.5)";
  EXPECT_NE(findEvent(EventType::IllegalBins, 371), nullptr) << "a default bin cannot be ignored (IEEE 1800-2023 19.5)";
}

// --- 19.5: initializers of instance constants --------------------------------

// The initializers "shall not appear with the covergroup constructor call in the
// body of any looping statement (see 12.7) or fork-join_none". The loop is
// around line 396. HLC gives this error for any constant assigned in a loop, also
// without a covergroup; the fork-join_none half of the rule is tested below.
TEST_F(Chapter19ErrorRulesTest, InstanceConstantInitializedInLoopWithNewIsRejected) {
  EXPECT_NE(findEvent(EventType::AssignmentToConst, "lim", 396, 7), nullptr)
      << "an instance constant cannot be initialized in a loop with the covergroup's new (IEEE 1800-2023 19.5)";
}

TEST_F(Chapter19ErrorRulesTest, InstanceConstantInitializedInForkWithNewIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'fork begin lim = 7; cg_fork = new; end join_none' initializes an "
                  "instance constant that the covergroup uses, but it is accepted (IEEE 1800-2023 19.5)";
  EXPECT_TRUE(hasInitializerErrorAt(410) || hasInitializerErrorAt(411))
      << "an instance constant cannot be initialized in a fork-join_none with the covergroup's new "
         "(IEEE 1800-2023 19.5)";
}

// "The initializers for such instance constants shall appear before the
// referring covergroup constructor call in the class constructor."
TEST_F(Chapter19ErrorRulesTest, InstanceConstantInitializedAfterNewIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'cg_late = new; lim = 5;' initializes the constant after the "
                  "covergroup that uses it is created, but it is accepted (IEEE 1800-2023 19.5)";
  EXPECT_TRUE(hasInitializerErrorAt(385) || hasInitializerErrorAt(384))
      << "an instance constant must be initialized before the covergroup's new (IEEE 1800-2023 19.5)";
}

// --- 19.5.1: bins of real coverpoints ----------------------------------------

// "A default bin for real expressions shall not have an array of bins (i.e., the
// [] or [N] notation is not allowed)."
TEST_F(Chapter19ErrorRulesTest, RealDefaultOpenBinArrayIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins real_open[] = default;' in a real coverpoint is accepted "
                  "(IEEE 1800-2023 19.5.1)";
  EXPECT_TRUE(hasBinErrorAt(433)) << "a real default bin cannot be an array (IEEE 1800-2023 19.5.1)";
}

TEST_F(Chapter19ErrorRulesTest, RealDefaultFixedBinArrayIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins real_fixed[3] = default;' in a real coverpoint is accepted "
                  "(IEEE 1800-2023 19.5.1)";
  EXPECT_TRUE(hasBinErrorAt(434)) << "a real default bin cannot be an array (IEEE 1800-2023 19.5.1)";
}

// 19.5.1.1: "with expressions are not allowed for bins of a real type."
TEST_F(Chapter19ErrorRulesTest, WithClauseInRealBinIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins real_with = {[2.0:3.0]} with (item > 2.5);' in a real coverpoint "
                  "is accepted (IEEE 1800-2023 19.5.1.1)";
  EXPECT_TRUE(hasBinErrorAt(435)) << "a real bin cannot have a with clause (IEEE 1800-2023 19.5.1.1)";
}

// 19.5.2: "Transition bins of real values are not allowed."
TEST_F(Chapter19ErrorRulesTest, RealTransitionBinIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins real_steps = (1.0 => 2.0);' in a real coverpoint is accepted "
                  "(IEEE 1800-2023 19.5.2)";
  EXPECT_TRUE(hasBinErrorAt(436)) << "a transition bin cannot be real (IEEE 1800-2023 19.5.2)";
}

// 19.5.4: "Wildcard specification of coverpoint bins of real types is not
// allowed."
TEST_F(Chapter19ErrorRulesTest, RealWildcardBinIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'wildcard bins real_wild = {[4.0:5.0]};' in a real coverpoint is "
                  "accepted (IEEE 1800-2023 19.5.4)";
  EXPECT_TRUE(hasBinErrorAt(437)) << "a wildcard bin cannot be real (IEEE 1800-2023 19.5.4)";
}

// --- 19.5.1.2: bins defined by an array --------------------------------------

// "Any array whose element type is assignment compatible with the coverpoint
// type is permitted, with the exception that associative arrays are not
// permitted."
TEST_F(Chapter19ErrorRulesTest, AssociativeArrayInBinIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins array_assoc = by_key;' with 'int by_key[int]' is accepted "
                  "(IEEE 1800-2023 19.5.1.2)";
  EXPECT_TRUE(hasBinErrorAt(448)) << "an associative array cannot define a bin (IEEE 1800-2023 19.5.1.2)";
}

TEST_F(Chapter19ErrorRulesTest, IncompatibleArrayInBinIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins array_string[] = names;' with 'string names[$]' is accepted for "
                  "an integral coverpoint (IEEE 1800-2023 19.5.1.2)";
  EXPECT_TRUE(hasBinErrorAt(449))
      << "string elements are not assignment compatible with the coverpoint (IEEE 1800-2023 19.5.1.2)";
}

// --- 19.5.2: transition bins -------------------------------------------------

// "Transitions that specify sequences of unbounded or undetermined varying
// length cannot be used with the multiple bins construct (the [] notation)."
TEST_F(Chapter19ErrorRulesTest, NonconsecutiveRepetitionInBinArrayIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins open_nonconsecutive[] = (3 [= 2]);' is accepted "
                  "(IEEE 1800-2023 19.5.2)";
  EXPECT_TRUE(hasBinErrorAt(460)) << "an unbounded transition cannot define a bin array (IEEE 1800-2023 19.5.2)";
}

TEST_F(Chapter19ErrorRulesTest, GotoRepetitionInBinArrayIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins open_goto[] = (3 [-> 2]);' is accepted (IEEE 1800-2023 19.5.2)";
  EXPECT_TRUE(hasBinErrorAt(461)) << "an unbounded transition cannot define a bin array (IEEE 1800-2023 19.5.2)";
}

// "A default sequence specification shall not accept multiple transition bins
// (i.e., the [] notation is not allowed)." The formal syntax has no such form,
// so 'sequence' on line 502 is a syntax error.
TEST_F(Chapter19ErrorRulesTest, DefaultSequenceBinArrayIsASyntaxError) {
  EXPECT_NE(findEvent(EventType::ParseError, 502, 29), nullptr)
      << "a default sequence bin cannot be an array (IEEE 1800-2023 19.5.2)";
}

// "Transition bin specifications of length 0 shall be illegal ... e.g., (0) ...
// or ... (0[*1])."
TEST_F(Chapter19ErrorRulesTest, SingleValueTransitionIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins zero_single = (3);' has no transition, but it is accepted "
                  "(IEEE 1800-2023 19.5.2)";
  EXPECT_TRUE(hasBinErrorAt(462)) << "a transition bin of length 0 is illegal (IEEE 1800-2023 19.5.2)";
}

TEST_F(Chapter19ErrorRulesTest, ValueRepeatedOnceIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins zero_repeat = (3 [* 1]);' has no transition, but it is accepted "
                  "(IEEE 1800-2023 19.5.2)";
  EXPECT_TRUE(hasBinErrorAt(463)) << "a transition bin of length 0 is illegal (IEEE 1800-2023 19.5.2)";
}

// Every constant in a transition, in order.
static void collectConstants(const hldb::Any *value, std::vector<std::string_view> &constants) {
  if (const hldb::Constant *const constant = any_cast<hldb::Constant>(value)) {
    constants.emplace_back(constant->getDecompile());
  } else if (const hldb::Operation *const operation = any_cast<hldb::Operation>(value)) {
    if (operation->getOperands() == nullptr) return;
    for (const hldb::Any *const operand : *operation->getOperands()) collectConstants(operand, constants);
  } else if (const hldb::Range *const range = any_cast<hldb::Range>(value)) {
    collectConstants(range->getLeftExpr(), constants);
    collectConstants(range->getRightExpr(), constants);
  }
}

// The constants of a bin of coverpoint cp_legal, in order.
static std::vector<std::string_view> getLegalStepConstants(const hldb::Design *design, std::string_view name) {
  std::vector<std::string_view> constants;
  const hldb::CoverBin *const bin = getBin(design, "bins_legal_steps_m", "cg_legal_steps", "cp_legal", name);
  if (bin != nullptr) collectConstants(bin->getValue(), constants);
  return constants;
}

// "A trans_list specifies one or more sets of ordered value transitions."
// 'bins two_sets = (1 => 2), (3 => 4);'
TEST_F(Chapter19ErrorRulesTest, TransitionListKeepsEverySet) {
  GTEST_SKIP() << "known gap: only the first set of a transition list is kept: 'bins two_sets = (1 => 2), (3 => 4);' "
                  "loses '3 => 4' (IEEE 1800-2023 19.5.2)";
  EXPECT_EQ(getLegalStepConstants(m_design, "two_sets"), (std::vector<std::string_view>{"1", "2", "3", "4"}));
}

// 'bins consecutive = (6 [* 5]);' is 6=>6=>6=>6=>6, so the count 5 or five values
// of 6 are both right.
TEST_F(Chapter19ErrorRulesTest, ConsecutiveRepetitionKeepsItsCount) {
  GTEST_SKIP() << "known gap: the repetition of a transition is lost: 'bins consecutive = (6 [* 5]);' keeps only the "
                  "value 6 (IEEE 1800-2023 19.5.2)";
  const std::vector<std::string_view> constants = getLegalStepConstants(m_design, "consecutive");
  ASSERT_FALSE(constants.empty());
  EXPECT_TRUE((std::find(constants.begin(), constants.end(), "5") != constants.end()) ||
              (constants == std::vector<std::string_view>(5u, "6")));
}

// 'bins goto_steps = (7 [-> 2] => 1);'
TEST_F(Chapter19ErrorRulesTest, GotoRepetitionKeepsItsCount) {
  GTEST_SKIP() << "known gap: the goto repetition of a transition is lost: 'bins goto_steps = (7 [-> 2] => 1);' keeps "
                  "only the values 7 and 1 (IEEE 1800-2023 19.5.2)";
  const std::vector<std::string_view> constants = getLegalStepConstants(m_design, "goto_steps");
  ASSERT_FALSE(constants.empty());
  EXPECT_NE(std::find(constants.begin(), constants.end(), "2"), constants.end());
}

// 'bins nonconsecutive = (1 => 8 [= 2] => 4);'
TEST_F(Chapter19ErrorRulesTest, NonconsecutiveRepetitionKeepsItsCount) {
  GTEST_SKIP() << "known gap: the nonconsecutive repetition of a transition is lost: "
                  "'bins nonconsecutive = (1 => 8 [= 2] => 4);' keeps only the values 1, 8 and 4 "
                  "(IEEE 1800-2023 19.5.2)";
  const std::vector<std::string_view> constants = getLegalStepConstants(m_design, "nonconsecutive");
  ASSERT_FALSE(constants.empty());
  EXPECT_NE(std::find(constants.begin(), constants.end(), "2"), constants.end());
}

// --- 19.5.5, 19.5.6: excluded transitions ------------------------------------

// "Ignored transition bins cannot specify a sequence of unbounded or
// undetermined varying length."
TEST_F(Chapter19ErrorRulesTest, UnboundedIgnoredTransitionIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'ignore_bins ignore_unbounded = (3 [= 2]);' is accepted "
                  "(IEEE 1800-2023 19.5.5)";
  EXPECT_TRUE(hasBinErrorAt(464)) << "an ignored transition cannot be unbounded (IEEE 1800-2023 19.5.5)";
}

// "Illegal transition bins cannot specify a sequence of unbounded or
// undetermined varying length."
TEST_F(Chapter19ErrorRulesTest, UnboundedIllegalTransitionIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'illegal_bins illegal_unbounded = (3 [-> 2]);' is accepted "
                  "(IEEE 1800-2023 19.5.6)";
  EXPECT_TRUE(hasBinErrorAt(465)) << "an illegal transition cannot be unbounded (IEEE 1800-2023 19.5.6)";
}

// --- 19.5.7: value resolution ------------------------------------------------

// The LRM example with 'bit signed [2:0] p2', which holds -4 to 3, requires a
// warning for [2:5] and [6:10] of b3 on line 490, and for [1:10] and 15 of
// b4 on line 491.
TEST_F(Chapter19ErrorRulesTest, BinValuesOutsideSignedCoverpointAreWarned) {
  EXPECT_NE(findEvent(EventType::UnmatchableBinValue, "b3", 490, 24), nullptr) << "5 in [2:5]";
  EXPECT_NE(findEvent(EventType::UnmatchableBinValue, "b3", 490, 31), nullptr) << "10 in [6:10]";
  EXPECT_NE(findEvent(EventType::UnmatchableBinValue, "b4", 491, 25), nullptr) << "10 in [1:10]";
  EXPECT_NE(findEvent(EventType::UnmatchableBinValue, "b4", 491, 30), nullptr) << "15";
}

// --- 19.6: cross coverage ----------------------------------------------------

// "A cross shall not directly include a real variable but may include
// coverpoints of real expressions."
TEST_F(Chapter19ErrorRulesTest, RealVariableInCrossIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'cx_direct_real : cross cp_first, r;' with 'real r' is accepted "
                  "(IEEE 1800-2023 19.6)";
  EXPECT_TRUE(hasCoverpointTypeErrorAt(514)) << "a cross cannot directly include a real variable (IEEE 1800-2023 19.6)";
}

// "Attempts to cross items from different coverage groups shall result in a
// compiler error."
TEST_F(Chapter19ErrorRulesTest, CrossItemOfAnotherCovergroupIsRejected) {
  GTEST_SKIP() << "no error implemented; in 'cx_other_group : cross cp_second, cp_first;' cp_first belongs to another "
                  "covergroup, but only a warning is reported (IEEE 1800-2023 19.6)";
  EXPECT_TRUE(hasReferenceErrorAt(518)) << "a cross item must be in the covergroup of the cross (IEEE 1800-2023 19.6)";
}

// "A cross name has limited visibility." It can follow only a covergroup
// variable or 'covergroup::', so a plain cx_named is not a visible name.
TEST_F(Chapter19ErrorRulesTest, CrossNameOutsideCovergroupIsRejected) {
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "cx_named", 532, 15), nullptr)
      << "a cross name needs a covergroup prefix (IEEE 1800-2023 19.6)";
}

TEST_F(Chapter19ErrorRulesTest, CrossNameAsCoverpointExpressionIsRejected) {
  GTEST_SKIP() << "no error implemented; 'cp_of_cross : coverpoint cx_named;' uses a cross as an expression, but only "
                  "a warning is reported (IEEE 1800-2023 19.6)";
  EXPECT_TRUE(hasReferenceErrorAt(529)) << "a cross name cannot be a coverpoint expression (IEEE 1800-2023 19.6)";
}

TEST_F(Chapter19ErrorRulesTest, CrossNameAsCrossItemIsRejected) {
  GTEST_SKIP() << "no error implemented; 'cx_of_cross : cross cx_named, cp_v;' uses a cross as a cross item, but only "
                  "a warning is reported (IEEE 1800-2023 19.6)";
  EXPECT_TRUE(hasReferenceErrorAt(530)) << "a cross name cannot be a cross item (IEEE 1800-2023 19.6)";
}

// "Functions declared within the cross shall not be visible outside that
// scope."
TEST_F(Chapter19ErrorRulesTest, CrossFunctionCalledInAnotherCoverpointIsRejected) {
  GTEST_SKIP() << "no error implemented; 'bins outside_cross = {cross_local(1)};' calls a function declared in a cross "
                  "from another coverpoint, but only a warning is reported (IEEE 1800-2023 19.6)";
  EXPECT_TRUE(hasReferenceErrorAt(547)) << "a function declared in a cross is local to it (IEEE 1800-2023 19.6)";
}

TEST_F(Chapter19ErrorRulesTest, CrossFunctionCalledOutsideCovergroupIsRejected) {
  GTEST_SKIP() << "no error implemented; 'initial v = cross_local(2);' calls a function declared in a cross from the "
                  "module, but only a warning is reported (IEEE 1800-2023 19.6)";
  EXPECT_TRUE(hasReferenceErrorAt(550)) << "a function declared in a cross is local to it (IEEE 1800-2023 19.6)";
}

// --- 19.6.1: bins of a cross -------------------------------------------------

static const hldb::CoverCross *getCross(const hldb::Design *design, std::string_view module, std::string_view cg,
                                        std::string_view cross) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>(module, design->getAllModules());
  if (mod == nullptr) return nullptr;
  const hldb::CoverGroup *const group = hldb::findByName<hldb::CoverGroup>(cg, mod->getCoverGroups());
  return (group == nullptr) ? nullptr : hldb::findByName<hldb::CoverCross>(cross, group->getStmts());
}

static const hldb::Any *getReferenced(const hldb::Any *expr) {
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
  return (ref == nullptr) ? nullptr : ref->getActual();
}

// The with clause of a bin of cx_with shall compare coverpoint cp_v with coverpoint cp_w.
static void expectWithClause(const hldb::CoverCross *cross, std::string_view name, int32_t opType) {
  ASSERT_NE(cross, nullptr);
  const hldb::CoverBin *const bin = hldb::findByName<hldb::CoverBin>(name, cross->getStmts());
  ASSERT_NE(bin, nullptr);
  ASSERT_NE(cross->getCrossItems(), nullptr);
  ASSERT_EQ(cross->getCrossItems()->size(), 2u);
  const hldb::Operation *const with = bin->getWith<hldb::Operation>();
  ASSERT_NE(with, nullptr);
  EXPECT_EQ(with->getOpType(), opType);
  ASSERT_NE(with->getOperands(), nullptr);
  ASSERT_EQ(with->getOperands()->size(), 2u);
  for (size_t i = 0; i < 2; ++i) {
    ASSERT_NE(getReferenced(with->getOperands()->at(i)), nullptr);
    EXPECT_EQ(getReferenced(with->getOperands()->at(i)), cross->getCrossItems()->at(i)->getActual());
  }
}

// "The with clause in a select_expression specifies that only those bin tuples in
// the subordinate select_expression for which sufficiently many value tuples
// satisfy the given with_covergroup_expression ... are selected."
TEST_F(Chapter19ErrorRulesTest, CrossBinSelectionKeepsWithClause) {
  GTEST_SKIP() << "known gap: the with clause of a cross bin is lost: 'bins with_select = binsof(cp_v) with "
                  "(cp_v == cp_w);' keeps only 'binsof(cp_v)' (IEEE 1800-2023 19.6.1.2)";
  expectWithClause(getCross(m_design, "cross_with_m", "cg_with", "cx_with"), "with_select", vpiEqOp);
}

// "When used with a with clause, the cross bin can be completely described using a
// with_covergroup_expression."
TEST_F(Chapter19ErrorRulesTest, CrossNameKeepsWithClause) {
  GTEST_SKIP() << "known gap: in 'bins with_cross = cx_with with (cp_v > cp_w);' the with expression is stored as the "
                  "value of the bin, not as its with clause (IEEE 1800-2023 19.6.1.2)";
  expectWithClause(getCross(m_design, "cross_with_m", "cg_with", "cx_with"), "with_cross", vpiGtOp);
}

// "When a cross_identifier is used as a select_expression, it selects all possible
// bin tuples."
TEST_F(Chapter19ErrorRulesTest, CrossNameSelectsEveryTuple) {
  GTEST_SKIP() << "known gap: the cross name in 'bins whole_cross = cx_with;' is lost: the bin has no value "
                  "(IEEE 1800-2023 19.6.1.2)";
  const hldb::CoverCross *const cross = getCross(m_design, "cross_with_m", "cg_with", "cx_with");
  ASSERT_NE(cross, nullptr);
  const hldb::CoverBin *const bin = hldb::findByName<hldb::CoverBin>("whole_cross", cross->getStmts());
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(getReferenced(bin->getValue()), cross);
}

// 19.6.1: binsof takes a coverage point or a coverage point bin.
TEST_F(Chapter19ErrorRulesTest, UnknownBinInCrossBinIsRejected) {
  GTEST_SKIP()
      << "no error implemented; 'binsof(cp_v.no_such_bin)' names a bin that coverpoint cp_v does not have, but "
         "only a warning is reported (IEEE 1800-2023 19.6.1)";
  EXPECT_TRUE(hasReferenceErrorAt(576)) << "binsof needs an existing coverpoint bin (IEEE 1800-2023 19.6.1)";
}

// "The integer_covergroup_expression shall evaluate to a positive integer or $".
TEST_F(Chapter19ErrorRulesTest, ZeroMatchesInCrossBinIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins zero_matches = cx_bad_bins with (cp_v < cp_w) matches 0;' is "
                  "accepted (IEEE 1800-2023 19.6.1.2)";
  EXPECT_TRUE(hasBinErrorAt(577)) << "the matches count of a cross bin must be positive (IEEE 1800-2023 19.6.1.2)";
}

// 19.6.1.4: "for cross bins the type of the queue shall be the cross's
// CrossQueueType".
TEST_F(Chapter19ErrorRulesTest, IntegerAsCrossBinSetIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins not_a_queue = 5;' in a cross is accepted, but 5 is not a queue of "
                  "value tuples (IEEE 1800-2023 19.6.1.4)";
  EXPECT_TRUE(hasBinErrorAt(578)) << "a cross bin set must have the type CrossQueueType (IEEE 1800-2023 19.6.1.4)";
}

// --- 19.6.1.3: types that a cross defines ------------------------------------

// The type that a name denotes, through any typedefs.
static const hldb::Typespec *getDefinedType(const hldb::RefTypespec *ref) {
  const hldb::Typespec *type = (ref == nullptr) ? nullptr : ref->getActual();
  while (const hldb::TypedefTypespec *const alias = any_cast<hldb::TypedefTypespec>(type)) {
    const hldb::Typedef *const definition = alias->getTypedef();
    if ((definition == nullptr) || (definition->getAlias() == nullptr)) return nullptr;
    type = definition->getAlias()->getActual();
  }
  return type;
}

// "The definition of CrossValType is a SystemVerilog struct consisting of one
// member for each coverpoint in the cross."
static void expectTupleType(const hldb::Typespec *type) {
  const hldb::StructTypespec *const typespec = any_cast<hldb::StructTypespec>(type);
  ASSERT_NE(typespec, nullptr);
  ASSERT_NE(typespec->getStruct(), nullptr);
  ASSERT_NE(typespec->getStruct()->getMembers(), nullptr);
  ASSERT_EQ(typespec->getStruct()->getMembers()->size(), 2u);
  EXPECT_EQ(typespec->getStruct()->getMembers()->at(0)->getName(), std::string_view("cp_v"));
  EXPECT_EQ(typespec->getStruct()->getMembers()->at(1)->getName(), std::string_view("cp_w"));
}

// "The cross types shall be considered as implicit typedefs in the body of the
// cross". 'CrossValType tuple;' in a function of the cross.
TEST_F(Chapter19ErrorRulesTest, CrossDefinesTupleType) {
  GTEST_SKIP() << "known gap: the type CrossValType, which every cross defines, is not known in the body of the cross: "
                  "'CrossValType tuple;' (IEEE 1800-2023 19.6.1.3)";
  const hldb::CoverCross *const cross = getCross(m_design, "cross_types_m", "cg_types", "cx_types");
  ASSERT_NE(cross, nullptr);
  const hldb::Function *const function = hldb::findByName<hldb::Function>("use_tuple", cross->getStmts());
  ASSERT_NE(function, nullptr);
  const hldb::Variable *const tuple = hldb::findByName<hldb::Variable>("tuple", function->getVariables());
  ASSERT_NE(tuple, nullptr);
  expectTupleType(getDefinedType(tuple->getTypespec()));
}

// "The definition of CrossQueueType is an unbounded queue of CrossValType
// elements." 'function CrossQueueType make_tuples(int count);'
TEST_F(Chapter19ErrorRulesTest, CrossDefinesTupleQueueType) {
  GTEST_SKIP() << "known gap: the type CrossQueueType, which every cross defines, is not known in the body of the "
                  "cross: 'function CrossQueueType make_tuples(int count);' (IEEE 1800-2023 19.6.1.3)";
  const hldb::CoverCross *const cross = getCross(m_design, "cross_types_m", "cg_types", "cx_types");
  ASSERT_NE(cross, nullptr);
  const hldb::Function *const function = hldb::findByName<hldb::Function>("make_tuples", cross->getStmts());
  ASSERT_NE(function, nullptr);
  const hldb::ArrayTypespec *const queue = any_cast<hldb::ArrayTypespec>(getDefinedType(function->getReturn()));
  ASSERT_NE(queue, nullptr);
  EXPECT_EQ(queue->getArrayType(), vpiQueueArray);
  expectTupleType(getDefinedType(queue->getElemTypespec()));
}

// "The scope of the type names is the cross itself and the types are not
// accessible outside this scope."
TEST_F(Chapter19ErrorRulesTest, CrossTypesOutsideTheCrossAreRejected) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "CrossValType", 599, 3), nullptr)
      << "CrossValType is local to a cross (IEEE 1800-2023 19.6.1.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "CrossQueueType", 600, 3), nullptr)
      << "CrossQueueType is local to a cross (IEEE 1800-2023 19.6.1.3)";
}

// --- 19.7: levels of the instance options ------------------------------------

// "Table 19-2 summarizes the syntactical level (covergroup, coverpoint, or cross)
// at which instance options can be specified." The options name and per_instance
// are for the covergroup only; Row722 covers the name of a coverpoint.
TEST_F(Chapter19ErrorRulesTest, CovergroupOnlyInstanceOptionsAreRejected) {
  EXPECT_NE(findEvent(EventType::IllegalOption, "per_instance", 609, 7), nullptr)
      << "a coverpoint cannot set per_instance (IEEE 1800-2023 19.7, Table 19-2)";
  EXPECT_NE(findEvent(EventType::IllegalOption, "name", 615, 7), nullptr)
      << "a cross cannot set name (IEEE 1800-2023 19.7, Table 19-2)";
  EXPECT_NE(findEvent(EventType::IllegalOption, "per_instance", 616, 7), nullptr)
      << "a cross cannot set per_instance (IEEE 1800-2023 19.7, Table 19-2)";
}

TEST_F(Chapter19ErrorRulesTest, GetInstCoverageOutsideCovergroupLevelIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'option.get_inst_coverage' in a coverpoint or a cross is accepted (IEEE "
                  "1800-2023 19.7, Table 19-2)";
  EXPECT_TRUE(hasOptionErrorAt(610))
      << "get_inst_coverage is for the covergroup only (IEEE 1800-2023 19.7, Table 19-2)";
  EXPECT_TRUE(hasOptionErrorAt(617))
      << "get_inst_coverage is for the covergroup only (IEEE 1800-2023 19.7, Table 19-2)";
}

TEST_F(Chapter19ErrorRulesTest, CrossNumPrintMissingInCoverpointIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'option.cross_num_print_missing' in a coverpoint is accepted (IEEE "
                  "1800-2023 19.7, Table 19-2)";
  EXPECT_TRUE(hasOptionErrorAt(611))
      << "a coverpoint cannot set cross_num_print_missing (IEEE 1800-2023 19.7, Table 19-2)";
}

TEST_F(Chapter19ErrorRulesTest, CrossRetainAutoBinsInCoverpointIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'option.cross_retain_auto_bins' in a coverpoint is accepted (IEEE "
                  "1800-2023 19.7, Table 19-2)";
  EXPECT_TRUE(hasOptionErrorAt(612))
      << "a coverpoint cannot set cross_retain_auto_bins (IEEE 1800-2023 19.7, Table 19-2)";
}

TEST_F(Chapter19ErrorRulesTest, AutoBinMaxInCrossIsRejected) {
  GTEST_SKIP()
      << "no diagnostic implemented; 'option.auto_bin_max' in a cross is accepted (IEEE 1800-2023 19.7, Table 19-2)";
  EXPECT_TRUE(hasOptionErrorAt(618)) << "a cross cannot set auto_bin_max (IEEE 1800-2023 19.7, Table 19-2)";
}

TEST_F(Chapter19ErrorRulesTest, DetectOverlapInCrossIsRejected) {
  GTEST_SKIP()
      << "no diagnostic implemented; 'option.detect_overlap' in a cross is accepted (IEEE 1800-2023 19.7, Table 19-2)";
  EXPECT_TRUE(hasOptionErrorAt(619)) << "a cross cannot set detect_overlap (IEEE 1800-2023 19.7, Table 19-2)";
}

// --- 19.7.1: levels of the type options --------------------------------------

// "Table 19-4 summarizes the syntactical level (covergroup, coverpoint, or cross)
// in which type options can be specified."
TEST_F(Chapter19ErrorRulesTest, StrobeOutsideCovergroupLevelIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'type_option.strobe' in a coverpoint or a cross is accepted (IEEE "
                  "1800-2023 19.7.1, Table 19-4)";
  EXPECT_TRUE(hasOptionErrorAt(630)) << "strobe is for the covergroup only (IEEE 1800-2023 19.7.1, Table 19-4)";
  EXPECT_TRUE(hasOptionErrorAt(635)) << "strobe is for the covergroup only (IEEE 1800-2023 19.7.1, Table 19-4)";
}

TEST_F(Chapter19ErrorRulesTest, MergeInstancesOutsideCovergroupLevelIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'type_option.merge_instances' in a coverpoint or a cross is accepted "
                  "(IEEE 1800-2023 19.7.1, Table 19-4)";
  EXPECT_TRUE(hasOptionErrorAt(631))
      << "merge_instances is for the covergroup only (IEEE 1800-2023 19.7.1, Table 19-4)";
  EXPECT_TRUE(hasOptionErrorAt(636))
      << "merge_instances is for the covergroup only (IEEE 1800-2023 19.7.1, Table 19-4)";
}

TEST_F(Chapter19ErrorRulesTest, DistributeFirstOutsideCovergroupLevelIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'type_option.distribute_first' in a coverpoint or a cross is accepted "
                  "(IEEE 1800-2023 19.7.1, Table 19-4)";
  EXPECT_TRUE(hasOptionErrorAt(632))
      << "distribute_first is for the covergroup only (IEEE 1800-2023 19.7.1, Table 19-4)";
  EXPECT_TRUE(hasOptionErrorAt(637))
      << "distribute_first is for the covergroup only (IEEE 1800-2023 19.7.1, Table 19-4)";
}

// --- 19.7, 19.7.1: values of options -----------------------------------------

// "Specifying a value for the same option more than once within the same
// covergroup definition shall be an error."
TEST_F(Chapter19ErrorRulesTest, InstanceOptionSetTwiceIsRejected) {
  GTEST_SKIP()
      << "no diagnostic implemented; 'option.goal = 95;' after 'option.goal = 90;' is accepted (IEEE 1800-2023 19.7)";
  EXPECT_TRUE(hasOptionErrorAt(648)) << "an option can be set only once (IEEE 1800-2023 19.7)";
}

TEST_F(Chapter19ErrorRulesTest, TypeOptionSetTwiceIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; a second 'type_option.comment' in the same covergroup is accepted (IEEE "
                  "1800-2023 19.7)";
  EXPECT_TRUE(hasOptionErrorAt(650)) << "a type option can be set only once (IEEE 1800-2023 19.7)";
}

// "Different instances of a covergroup cannot assign different values to type
// options. This is syntactically disallowed because these options can only be
// initialized via constant expressions (see 11.2.1)."
TEST_F(Chapter19ErrorRulesTest, TypeOptionWithFormalIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'type_option.goal = formal;' with a formal argument of the covergroup is "
                  "accepted (IEEE 1800-2023 19.7.1)";
  EXPECT_TRUE(hasOptionErrorAt(651)) << "a type option needs a constant expression (IEEE 1800-2023 19.7.1)";
}

// Table 19-3, weight: "The specified weight shall be a non-negative integral
// value." Row719 covers option.weight.
TEST_F(Chapter19ErrorRulesTest, NegativeTypeWeightIsRejected) {
  GTEST_SKIP()
      << "no diagnostic implemented; 'type_option.weight = -2;' is accepted (IEEE 1800-2023 19.7.1, Table 19-3)";
  EXPECT_TRUE(hasOptionErrorAt(652)) << "a weight cannot be negative (IEEE 1800-2023 19.7.1, Table 19-3)";
}

// --- 19.8.1: formals of an overridden sample method --------------------------

// "Formal sample arguments shall not designate an output direction."
TEST_F(Chapter19ErrorRulesTest, OutputSampleFormalIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'with function sample(output int sampled_out)' is accepted "
                  "(IEEE 1800-2023 19.8.1)";
  EXPECT_TRUE(hasErrorAt(659, {EventType::IllegalQualifier}))
      << "a sample formal cannot be an output (IEEE 1800-2023 19.8.1)";
}

TEST_F(Chapter19ErrorRulesTest, InoutSampleFormalIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'with function sample(inout int sampled_inout)' is accepted "
                  "(IEEE 1800-2023 19.8.1)";
  EXPECT_TRUE(hasErrorAt(662, {EventType::IllegalQualifier}))
      << "a sample formal cannot be an inout (IEEE 1800-2023 19.8.1)";
}

// "Hence, it shall be an error for the same argument name to be specified in both
// argument lists."
TEST_F(Chapter19ErrorRulesTest, SampleFormalRepeatingCovergroupFormalIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'covergroup cg_same_name(int twice) with function sample(int twice, "
                  "bit b)' is accepted (IEEE 1800-2023 19.8.1)";
  EXPECT_TRUE(hasDuplicateLabelErrorAt(665)) << "covergroup and sample formals share one scope (IEEE 1800-2023 19.8.1)";
}

// "It shall be an error to use a sample formal argument in any context other than
// a coverpoint or conditional guard expression." Row728 covers an option.
TEST_F(Chapter19ErrorRulesTest, SampleFormalInBinValueIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'bins sampled_bound = {[0:sampled]};' uses the sample formal in a bin, "
                  "but it is accepted (IEEE 1800-2023 19.8.1)";
  EXPECT_TRUE(hasReferenceErrorAt(674)) << "a sample formal cannot define a bin (IEEE 1800-2023 19.8.1)";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
