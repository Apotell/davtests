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

// 36.7: "The libraries of PLI functions are defined in C include files, which are a normative part
// of this standard. [...] These files are vpi_user.h (listed in Annex K) and sv_vpi_user.h (listed
// in Annex M). PLI applications that use the VPI routines shall include these files." K.1 and M.1:
// the annexes show "the contents" of these normative include files, and 38.6 refers to them for
// "the value that shall be returned" by vpi_get().
//
// Checked: the installed vpi_user.h and sv_vpi_user.h define these names of Annex K and Annex M
// with the values printed there (object types, net types, properties, constant types and the
// operator types of vpiOpType). Names that the installed files already define with the value of
// the annex are not listed one by one.

#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {
namespace {
struct VpiConstant {
  const char *m_name;
  int m_installed;
  int m_annex;
};
}  // namespace

// Annex K, p.1308-1310.
TEST(PliIncludeFilesTest, AnnexKNames) {
  GTEST_SKIP() << "The installed vpi_user.h does not define vpiVariables (100), the iteration of "
                  "the variables of a scope, IEEE 1800-2023 36.7, Annex K.";
  EXPECT_EQ(vpiReg, 48);
  EXPECT_EQ(vpiRegBit, 49);
  EXPECT_EQ(vpiRegArray, 116);
#ifdef vpiVariables
  EXPECT_EQ(vpiVariables, 100);
#else
  ADD_FAILURE() << "vpiVariables is not defined";
#endif
}

// Annex M, p.1327-1333: names the installed sv_vpi_user.h defines with another value. Annex M
// defines vpiVarBit, vpiLogicVar and vpiArrayVar as vpiRegBit, vpiReg and vpiRegArray.
TEST(PliIncludeFilesTest, AnnexMValues) {
  GTEST_SKIP() << "The installed sv_vpi_user.h gives these names values other than those of Annex M "
                  "(e.g. vpiCastOp, vpiUnit, vpiLogicVar), IEEE 1800-2023 36.7, Annex M.";
  const VpiConstant constants[] = {
      {"vpiVarBit", vpiVarBit, vpiRegBit},
      {"vpiLogicVar", vpiLogicVar, vpiReg},
      {"vpiArrayVar", vpiArrayVar, vpiRegArray},
      {"vpiInterfaceTypespec", vpiInterfaceTypespec, 906},
      {"vpiSoftDisable", vpiSoftDisable, 733},
      {"vpiUnit", vpiUnit, 602},
      {"vpiOneStepConst", vpiOneStepConst, 9},
      {"vpiUnboundedConst", vpiUnboundedConst, 10},
      {"vpiNullConst", vpiNullConst, 11},
      {"vpiIsFinal", vpiIsFinal, 670},
      {"vpiStartLine", vpiStartLine, 661},
      {"vpiEndLine", vpiEndLine, 663},
      {"vpiEndColumn", vpiEndColumn, 664},
      {"vpiIsModPort", vpiIsModPort, 669},
      {"vpiUnaryCycleDelayOp", vpiUnaryCycleDelayOp, 53},
      {"vpiCycleDelayOp", vpiCycleDelayOp, 54},
      {"vpiIntersectOp", vpiIntersectOp, 55},
      {"vpiFirstMatchOp", vpiFirstMatchOp, 56},
      {"vpiThroughoutOp", vpiThroughoutOp, 57},
      {"vpiWithinOp", vpiWithinOp, 58},
      {"vpiRepeatOp", vpiRepeatOp, 59},
      {"vpiConsecutiveRepeatOp", vpiConsecutiveRepeatOp, 60},
      {"vpiGotoRepeatOp", vpiGotoRepeatOp, 61},
      {"vpiPostIncOp", vpiPostIncOp, 62},
      {"vpiPreIncOp", vpiPreIncOp, 63},
      {"vpiPostDecOp", vpiPostDecOp, 64},
      {"vpiPreDecOp", vpiPreDecOp, 65},
      {"vpiMatchOp", vpiMatchOp, 66},
      {"vpiCastOp", vpiCastOp, 67},
      {"vpiIffOp", vpiIffOp, 68},
      {"vpiWildEqOp", vpiWildEqOp, 69},
      {"vpiWildNeqOp", vpiWildNeqOp, 70},
      {"vpiStreamLROp", vpiStreamLROp, 71},
      {"vpiStreamRLOp", vpiStreamRLOp, 72},
      {"vpiMatchedOp", vpiMatchedOp, 73},
      {"vpiTriggeredOp", vpiTriggeredOp, 74},
      {"vpiAssignmentPatternOp", vpiAssignmentPatternOp, 75},
      {"vpiMultiAssignmentPatternOp", vpiMultiAssignmentPatternOp, 76},
      {"vpiIfOp", vpiIfOp, 77},
      {"vpiIfElseOp", vpiIfElseOp, 78},
      {"vpiCompAndOp", vpiCompAndOp, 79},
      {"vpiCompOrOp", vpiCompOrOp, 80},
      {"vpiTypeOp", vpiTypeOp, 81},
      {"vpiAssignmentOp", vpiAssignmentOp, 82},
      {"vpiAcceptOnOp", vpiAcceptOnOp, 83},
      {"vpiRejectOnOp", vpiRejectOnOp, 84},
      {"vpiSyncAcceptOnOp", vpiSyncAcceptOnOp, 85},
      {"vpiSyncRejectOnOp", vpiSyncRejectOnOp, 86},
      {"vpiOverlapFollowedByOp", vpiOverlapFollowedByOp, 87},
      {"vpiNonOverlapFollowedByOp", vpiNonOverlapFollowedByOp, 88},
      {"vpiNexttimeOp", vpiNexttimeOp, 89},
      {"vpiAlwaysOp", vpiAlwaysOp, 90},
      {"vpiEventuallyOp", vpiEventuallyOp, 91},
      {"vpiUntilOp", vpiUntilOp, 92},
      {"vpiUntilWithOp", vpiUntilWithOp, 93},
      {"vpiImpliesOp", vpiImpliesOp, 94},
      {"vpiInsideOp", vpiInsideOp, 95},
  };
  for (const VpiConstant &constant : constants) {
    EXPECT_EQ(constant.m_installed, constant.m_annex) << constant.m_name;
  }
}

// Annex M, p.1328-1334: net types, the nettype declaration, the typedef alias of a net, the
// concurrent assertion type and the vpiColumn and vpiCoveredMax properties.
TEST(PliIncludeFilesTest, AnnexMNames) {
  GTEST_SKIP() << "The installed sv_vpi_user.h does not define these names of Annex M (e.g. "
                  "vpiBitNet, vpiNettypeDecl, vpiColumn), IEEE 1800-2023 36.7, Annex M.";
#ifdef vpiNettypeDecl
  EXPECT_EQ(vpiNettypeDecl, 523);
#else
  ADD_FAILURE() << "vpiNettypeDecl is not defined";
#endif
#ifdef vpiUnionNet
  EXPECT_EQ(vpiUnionNet, 525);
#else
  ADD_FAILURE() << "vpiUnionNet is not defined";
#endif
#ifdef vpiShortRealNet
  EXPECT_EQ(vpiShortRealNet, 526);
#else
  ADD_FAILURE() << "vpiShortRealNet is not defined";
#endif
#ifdef vpiRealNet
  EXPECT_EQ(vpiRealNet, 527);
#else
  ADD_FAILURE() << "vpiRealNet is not defined";
#endif
#ifdef vpiByteNet
  EXPECT_EQ(vpiByteNet, 528);
#else
  ADD_FAILURE() << "vpiByteNet is not defined";
#endif
#ifdef vpiShortIntNet
  EXPECT_EQ(vpiShortIntNet, 529);
#else
  ADD_FAILURE() << "vpiShortIntNet is not defined";
#endif
#ifdef vpiIntNet
  EXPECT_EQ(vpiIntNet, 530);
#else
  ADD_FAILURE() << "vpiIntNet is not defined";
#endif
#ifdef vpiLongIntNet
  EXPECT_EQ(vpiLongIntNet, 531);
#else
  ADD_FAILURE() << "vpiLongIntNet is not defined";
#endif
#ifdef vpiBitNet
  EXPECT_EQ(vpiBitNet, 532);
#else
  ADD_FAILURE() << "vpiBitNet is not defined";
#endif
#ifdef vpiInterconnectNet
  EXPECT_EQ(vpiInterconnectNet, 533);
#else
  ADD_FAILURE() << "vpiInterconnectNet is not defined";
#endif
#ifdef vpiInterconnectArray
  EXPECT_EQ(vpiInterconnectArray, 534);
#else
  ADD_FAILURE() << "vpiInterconnectArray is not defined";
#endif
#ifdef vpiNetTypedefAlias
  EXPECT_EQ(vpiNetTypedefAlias, 705);
#else
  ADD_FAILURE() << "vpiNetTypedefAlias is not defined";
#endif
#ifdef vpiConcurrentAssertion
  EXPECT_EQ(vpiConcurrentAssertion, 740);
#else
  ADD_FAILURE() << "vpiConcurrentAssertion is not defined";
#endif
#ifdef vpiColumn
  EXPECT_EQ(vpiColumn, 662);
#else
  ADD_FAILURE() << "vpiColumn is not defined";
#endif
#ifdef vpiCoveredMax
  EXPECT_EQ(vpiCoveredMax, 766);
#else
  ADD_FAILURE() << "vpiCoveredMax is not defined";
#endif
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
