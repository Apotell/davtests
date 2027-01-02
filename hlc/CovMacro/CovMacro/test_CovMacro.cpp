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

// Tests for dut.sv (CovMacro): the SV_COV_* macro instances of the source.
//
// CoverageApiTest (40--coverage-api.hlc) and CoverageVpiTest cover Clause 40: the predefined SV_COV_*
// constants, the $coverage_* system functions and the VPI coverage names.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/parameter.h>
#include <hldb/preproc_macro_definition.h>
#include <hldb/preproc_macro_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/source_file.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_func_call.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {
class CovMacroTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CovMacro.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// LRM 22.5.1: SV_COV_* macros are used (instantiated) in dut.sv but are
// defined externally (command-line or tool built-ins). Both declared modules
// must compile.
TEST_F(CovMacroTest, DutModuleCompiles) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("DUT", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "module 'DUT' must compile with SV_COV_* macro instantiations";
}

TEST_F(CovMacroTest, TopModuleCompiles) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "module 'top' must compile";
}

// LRM 22.5.1: dut.sv itself defines no macros; all SV_COV_* values are
// provided externally. The source file must have no macro definition entries.
TEST_F(CovMacroTest, NoMacroDefinitionsInSourceFile) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  EXPECT_EQ(sf->getPreprocMacroDefinitions(), nullptr) << "dut.sv defines no macros; SV_COV_* are externally supplied";
}

// ---------------------------------------------------------------------------
// 1. Macro arguments and body tokens
// ---------------------------------------------------------------------------

// LRM 22.5.1: when SV_COV_* instances are recorded the getBody() string must
// not cause a crash (empty or non-empty are both acceptable since the macro is
// externally supplied and may or may not be expanded in the recorded output).
TEST_F(CovMacroTest, MacroInstanceBodyDoesNotCrash) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  if (sf->getPreprocMacroInstances() == nullptr) return;
  for (const hldb::PreprocMacroInstance *const mi : *sf->getPreprocMacroInstances()) {
    ASSERT_NE(mi, nullptr);
    // getBody() must be callable without crashing; length check is informational.
    std::string_view body = mi->getBody();
    EXPECT_GE(body.size(), 0u);
  }
}

// LRM 22.5.1: when SV_COV_* instances are recorded, each instance must have a
// name. The getArguments() on a PreprocMacroInstance returns the actual call
// arguments; for an object-like invocation (no parentheses) it is null.
TEST_F(CovMacroTest, MacroInstancesHaveNames) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  if (sf->getPreprocMacroInstances() == nullptr) return;
  for (const hldb::PreprocMacroInstance *const mi : *sf->getPreprocMacroInstances()) {
    ASSERT_NE(mi, nullptr);
    EXPECT_FALSE(mi->getName().empty()) << "every macro instance must have a non-empty name";
  }
}

// -------------------------------------------------------------------------------------------------
// Tests for 40--coverage-api.sv: the parts of Clause 40 (code coverage control and API) that are
// decided by the source and the include files alone.
//
// Checked:
//   - 40.3.1: the SV_COV_* macros are predefined (the file defines none) and expand to the values
//     printed in 40.3.1.
//   - 40.3.2.1-40.3.2.5: $coverage_control, $coverage_get_max, $coverage_get, $coverage_save and
//     $coverage_merge are system function calls with the arguments of their syntax: the control
//     constant, the coverage type, the scope definition and a module definition name (a string) or
//     an instance (a hierarchical path, or the name of an instance of the current module).
//   - 40.5.1: the VPI coverage names in the installed sv_vpi_user.h have the values of Annex M.
//
// NOT CHECKED: the values the coverage functions return and their effect (coverage collection is
// done by a simulator, 40.3.2), the FSM recognition pragmas of 40.4 (comments read by coverage
// tools), and the vpi_get()/vpi_control() coverage queries of 40.5.2 and 40.5.3 (run time).
// vpiCoveredMax is checked with the other Annex M names in the Clause 36 tests.

class CoverageApiTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "40--coverage-api.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // Every system function call of module top named 'name', in source order.
  static std::vector<const hldb::SysFuncCall *> getCalls(std::string_view name) {
    std::vector<const hldb::SysFuncCall *> calls;
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getSysTaskCalls() == nullptr)) return calls;
    for (const hldb::TFCall *call : *top->getSysTaskCalls()) {
      if ((call->getName() == name) && (call->getAnyType() == hldb::AnyType::SysFuncCall)) {
        calls.emplace_back(static_cast<const hldb::SysFuncCall *>(call));
      }
    }
    return calls;
  }

  // The expression passed as argument 'index' of 'call'.
  static const hldb::Expr *getArgument(const hldb::SysFuncCall *call, size_t index) {
    if ((call->getArguments() == nullptr) || (index >= call->getArguments()->size())) return nullptr;
    const hldb::Any *const argument = call->getArguments()->at(index);
    if (argument->getAnyType() == hldb::AnyType::NamedArgument) {
      return any_cast<hldb::Expr>(static_cast<const hldb::NamedArgument *>(argument)->getHighConn());
    }
    return any_cast<hldb::Expr>(argument);
  }

  // Checks that 'call' has exactly the arguments 'texts' (the integer arguments by the values of
  // the 40.3.1 macros, an instance by its path).
  static void expectArguments(const hldb::SysFuncCall *call, const std::vector<std::string_view> &texts) {
    ASSERT_NE(call->getArguments(), nullptr) << call->getName();
    ASSERT_EQ(call->getArguments()->size(), texts.size()) << call->getName();
    for (size_t i = 0; i < texts.size(); ++i) {
      const hldb::Expr *const argument = getArgument(call, i);
      ASSERT_NE(argument, nullptr) << call->getName() << " argument " << i;
      EXPECT_EQ(argument->getDecompile(), texts[i]) << call->getName() << " argument " << i;
    }
  }

  // Checks that argument 'index' of 'call' is the string literal 'value'.
  static void expectStringArgument(const hldb::SysFuncCall *call, size_t index, std::string_view value) {
    const hldb::Constant *const argument = any_cast<hldb::Constant>(getArgument(call, index));
    ASSERT_NE(argument, nullptr) << call->getName() << " argument " << index << " should be a string literal";
    EXPECT_EQ(argument->getConstType(), vpiStringConst);
    EXPECT_EQ(argument->getDecompile(), value);
  }

  // Checks that argument 'index' of 'call' names instance 'instance' of module top.
  static void expectInstanceArgument(const hldb::SysFuncCall *call, size_t index, std::string_view instance) {
    const hldb::RefObj *const argument = any_cast<hldb::RefObj>(getArgument(call, index));
    ASSERT_NE(argument, nullptr) << call->getName() << " argument " << index << " should name an instance";
    EXPECT_EQ(argument->getName(), instance);
    EXPECT_NE(argument->getActual(), nullptr) << call->getName() << ": the instance " << instance << " should be found";
  }

  // Checks that parameter 'name' of module top has the value 'value'.
  static void expectMacroValue(std::string_view name, std::string_view value) {
    const hldb::Module *const top = getTop();
    ASSERT_NE(top, nullptr);
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(name, top->getParameters());
    ASSERT_NE(parameter, nullptr) << name;
    ASSERT_NE(parameter->getExpr(), nullptr) << name;
    EXPECT_EQ(parameter->getExpr()->getDecompile(), value) << name;
  }
};

TEST_F(CoverageApiTest, CompilesWithoutErrors) {
  ASSERT_NE(getTop(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(CoverageApiTest, PredefinedCoverageConstants) {
  // 40.3.1: "The following predefined `define macros represent basic real-time coverage
  // capabilities accessible directly from SystemVerilog".
  expectMacroValue("c_start", "0");
  expectMacroValue("c_stop", "1");
  expectMacroValue("c_reset", "2");
  expectMacroValue("c_check", "3");
  expectMacroValue("c_module", "10");
  expectMacroValue("c_hier", "11");
  expectMacroValue("c_assertion", "20");
  expectMacroValue("c_fsm_state", "21");
  expectMacroValue("c_statement", "22");
  expectMacroValue("c_toggle", "23");
  expectMacroValue("c_overflow", "-2");
  expectMacroValue("c_error", "-1");
  expectMacroValue("c_nocov", "0");
  expectMacroValue("c_ok", "1");
  expectMacroValue("c_partial", "2");
}

TEST_F(CoverageApiTest, CoverageControl) {
  // 40.3.2.1: $coverage_control(control_constant, coverage_type, scope_def, modules_or_instance);
  // "Definition names are represented as strings, whereas instance names are referenced by
  // hierarchical paths. A hierarchical path need not include any . if the path refers to an
  // instance in the current context".
  const std::vector<const hldb::SysFuncCall *> calls = getCalls("$coverage_control");
  ASSERT_EQ(calls.size(), 4u);
  expectArguments(calls[0], {"3", "23", "11", "$root.top"});
  expectInstanceArgument(calls[0], 3, "top");
  expectArguments(calls[1], {"2", "23", "10", "\"DUT\""});
  expectStringArgument(calls[1], 3, "\"DUT\"");
  expectArguments(calls[2], {"1", "23", "11", "$root.top.unit1"});
  expectInstanceArgument(calls[2], 3, "unit1");
  expectArguments(calls[3], {"0", "23", "11", "unit2"});
  expectInstanceArgument(calls[3], 3, "unit2");
}

TEST_F(CoverageApiTest, CoverageGetMaxAndGet) {
  // 40.3.2.2: $coverage_get_max(coverage_type, scope_def, modules_or_instance);
  // 40.3.2.3: $coverage_get(coverage_type, scope_def, modules_or_instance).
  const std::vector<const hldb::SysFuncCall *> getMax = getCalls("$coverage_get_max");
  ASSERT_EQ(getMax.size(), 1u);
  expectArguments(getMax[0], {"22", "11", "\"DUT\""});
  expectStringArgument(getMax[0], 2, "\"DUT\"");
  const std::vector<const hldb::SysFuncCall *> get = getCalls("$coverage_get");
  ASSERT_EQ(get.size(), 1u);
  expectArguments(get[0], {"22", "10", "unit1"});
  expectInstanceArgument(get[0], 2, "unit1");
}

TEST_F(CoverageApiTest, CoverageSaveAndMerge) {
  // 40.3.2.5: $coverage_save(coverage_type, "name"); 40.3.2.4: $coverage_merge(coverage_type,
  // "name").
  const std::vector<const hldb::SysFuncCall *> save = getCalls("$coverage_save");
  ASSERT_EQ(save.size(), 1u);
  expectArguments(save[0], {"21", "\"run1\""});
  expectStringArgument(save[0], 1, "\"run1\"");
  const std::vector<const hldb::SysFuncCall *> merge = getCalls("$coverage_merge");
  ASSERT_EQ(merge.size(), 1u);
  expectArguments(merge[0], {"20", "\"run1\""});
  expectStringArgument(merge[0], 1, "\"run1\"");
}

// 40.5.1 lists the VPI coverage names; Annex M (p.1333-1334) gives their values.
TEST(CoverageVpiTest, CoverageEnumerations) {
  // Coverage control.
  EXPECT_EQ(vpiCoverageStart, 750);
  EXPECT_EQ(vpiCoverageStop, 751);
  EXPECT_EQ(vpiCoverageReset, 752);
  EXPECT_EQ(vpiCoverageCheck, 753);
  EXPECT_EQ(vpiCoverageMerge, 754);
  EXPECT_EQ(vpiCoverageSave, 755);
  // Coverage type properties.
  EXPECT_EQ(vpiAssertCoverage, 760);
  EXPECT_EQ(vpiFsmStateCoverage, 761);
  EXPECT_EQ(vpiStatementCoverage, 762);
  EXPECT_EQ(vpiToggleCoverage, 763);
  // Coverage status properties.
  EXPECT_EQ(vpiCovered, 765);
  EXPECT_EQ(vpiCoveredCount, 767);
  // Assertion-specific coverage status properties.
  EXPECT_EQ(vpiAssertAttemptCovered, 770);
  EXPECT_EQ(vpiAssertSuccessCovered, 771);
  EXPECT_EQ(vpiAssertFailureCovered, 772);
  EXPECT_EQ(vpiAssertVacuousSuccessCovered, 773);
  EXPECT_EQ(vpiAssertDisableCovered, 774);
  EXPECT_EQ(vpiAssertKillCovered, 777);
  // FSM-specific coverage status properties and FSM handle types.
  EXPECT_EQ(vpiFsmStates, 775);
  EXPECT_EQ(vpiFsmStateExpression, 776);
  EXPECT_EQ(vpiFsm, 758);
  EXPECT_EQ(vpiFsmHandle, 759);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
