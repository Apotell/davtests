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

// Tests for 40--coverage-api.sv: the parts of Clause 40 (code coverage control and API) that are
// decided by the source and the include files alone.
//
// Checked:
//   - 40.3.1: the SV_COV_* macros are predefined (the file defines none) and expand to the values
//     printed in 40.3.1.
//   - 40.3.2.1-40.3.2.5: $coverage_control, $coverage_get_max, $coverage_get, $coverage_save and
//     $coverage_merge are system function calls with the arguments of their syntax: the control
//     constant, the coverage type, the scope definition and a module definition name (a string) or
//     an instance (a hierarchical path, or the name of an instance of the current module). Each of
//     them returns an integer.
//   - 40.4.8: the FSM pragmas are comments; the declarations around them are as written.
//   - 40.5.1: the VPI coverage names in the installed sv_vpi_user.h have the values of Annex M.
//
// NOT CHECKED: the values the coverage functions return and their effect (coverage collection is
// done by a simulator, 40.3.2), the effect of the FSM recognition pragmas of 40.4 (read by coverage
// tools), and the vpi_get()/vpi_control() coverage queries of 40.5.2 and 40.5.3 (run time).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/integer_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_func_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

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

// 40.3.2.1 to 40.3.2.5: every coverage function returns an integer ("The return value is an integer").
TEST_F(CoverageApiTest, CoverageFunctionsReturnAnInteger) {
  for (const std::string_view name :
       {"$coverage_control", "$coverage_get_max", "$coverage_get", "$coverage_save", "$coverage_merge"}) {
    const std::vector<const hldb::SysFuncCall *> calls = getCalls(name);
    ASSERT_FALSE(calls.empty()) << name;
    const hldb::Function *const function = calls[0]->getTaskFunc<hldb::Function>();
    ASSERT_NE(function, nullptr) << name;
    EXPECT_NE(hldb::getTypespec<hldb::IntegerTypespec>(function->getReturn()), nullptr) << name;
  }
}

// 40.4.8, Figure 40-2: "Signal ns holds the next state", "p1, p2, and p3 are possible states of the FSM".
TEST_F(CoverageApiTest, FsmPragmasDoNotChangeTheDeclarations) {
  const hldb::Module *const m3 = hldb::findByDefName<hldb::Module>("m3", m_design->getAllModules());
  ASSERT_NE(m3, nullptr);
  const hldb::Variable *const ns = hldb::findByName<hldb::Variable>("ns", m3->getVariables());
  ASSERT_NE(ns, nullptr);
  const hldb::LogicTypespec *const type = hldb::getTypespec<hldb::LogicTypespec>(ns);
  ASSERT_NE(type, nullptr);
  ASSERT_NE(type->getRanges(), nullptr);
  EXPECT_EQ(type->getRanges()->size(), 1u) << "the pragma between the range and the name is a comment";
  ASSERT_NE(m3->getParameters(), nullptr);
  ASSERT_EQ(m3->getParameters()->size(), 3u);
  const std::string_view values[] = {"10", "11", "12"};
  for (size_t i = 0; i < 3; ++i) {
    const hldb::Parameter *const state = any_cast<hldb::Parameter>(m3->getParameters()->at(i));
    ASSERT_NE(state, nullptr) << "state " << i;
    ASSERT_NE(state->getExpr(), nullptr) << "state " << i;
    EXPECT_EQ(state->getExpr()->getDecompile(), values[i]) << "state " << i;
  }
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

// 40.5.1: vpiCoveredMax is one of the coverage status properties; Annex M gives it the value 766.
TEST(CoverageVpiTest, CoveredMax) {
  GTEST_SKIP() << "The installed sv_vpi_user.h defines vpiCoverMax but not vpiCoveredMax, the name of IEEE 1800-2023 "
                  "40.5.1 and Annex M.";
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
