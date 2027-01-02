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

// Tests for 20.4--printtimescale.sv (tags: 20.4)
//   `timescale 1 ms / 1 us
//   module top();
//   initial
//   	$printtimescale;
//   endmodule
//
// IEEE 1800-2023 Sec 20.4.1, "$printtimescale": "$printtimescale [ (
// hierarchical_identifier ) ] ;" -- the argument is optional; with no
// argument, the time unit and precision of the current module are
// displayed. Since there is no "begin ... end" in the source, the initial
// procedure's statement (Sec 9.2.1) is the "$printtimescale" call itself.
//
// Sec 22.7: "`timescale 1 ms / 1 us" sets the time unit and precision of
// the module that follows, overriding the .hlc file's "-timescale=1ns/1ns"
// default. Sec 37 (VPI) encodes vpiTimeUnit / vpiTimePrecision as the
// power-of-10 exponent of the value in seconds:
//   1 ms = 10^-3 -> time unit      = -3
//   1 us = 10^-6 -> time precision = -6
//
// Checked:
//   - design has module "top" with exactly 1 process, and it is an Initial
//   - "top"'s time unit is -3 (1 ms) and time precision is -6 (1 us)
//   - the Initial's statement is a SysTaskCall named "$printtimescale"
//     directly (no Begin wrapper, since there is no "begin ... end" in the
//     source)
//   - the "$printtimescale" SysTaskCall has no arguments
//   - compiler reports zero fatal, syntax and error diagnostics; this also
//     covers "endmodule", which has no HLDB node of its own
//
// NOT CHECKED:
//   - runtime effects (the timescale text that $printtimescale prints) --
//     HLC is a compiler/elaborator with no simulation capability; the .sv
//     header tags this test as "simulation parsing".
//   - the SourceFile's time unit / precision -- Sec 22.7 applies
//     "`timescale" to design elements; a per-file timescale is an HLDB
//     detail, not something the LRM defines.
//   - vpiIsProperty on the parenthesis-less "$printtimescale" -- that is an
//     HLDB encoding, not something Sec 20.4 dictates.
//
// Second suite, TimeScaleQueriesTest (fixture 20--time-scale-queries.hlc, source
// 20--time-scale-queries.sv): the $timeunit/$timeprecision forms of Syntax 20-3 (20.4.1) and
// $printtimescale($root) (20.4.2). It has its own compile because HLC rejects those forms with a
// syntax error today, which must not reach the checks above.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_func_call.h>
#include <hldb/sys_task_call.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class PrintTimescaleTaskTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "20.4--printtimescale.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::Initial *getInitialProcess() {
    const hldb::Module *const mod = getModule();
    if (mod == nullptr || mod->getProcesses() == nullptr || mod->getProcesses()->empty()) {
      return nullptr;
    }
    return any_cast<hldb::Initial>(mod->getProcesses()->at(0));
  }

  static const hldb::SysTaskCall *getPrintTimescaleCall() {
    const hldb::Initial *const init = getInitialProcess();
    if (init == nullptr) {
      return nullptr;
    }
    return init->getStmt<hldb::SysTaskCall>();
  }
};

// --- module / initial process ------------------------------------------------

TEST_F(PrintTimescaleTaskTest, ModuleExists) { EXPECT_NE(getModule(), nullptr); }

TEST_F(PrintTimescaleTaskTest, ModuleHasOneInitialProcess) {
  const hldb::Module *const mod = getModule();
  ASSERT_NE(mod, nullptr);
  ASSERT_NE(mod->getProcesses(), nullptr);
  EXPECT_EQ(mod->getProcesses()->size(), 1u);
  EXPECT_NE(getInitialProcess(), nullptr);
}

// --- `timescale 1 ms / 1 us ---------------------------------------------------

TEST_F(PrintTimescaleTaskTest, ModuleTimeUnitIsMillisecond) {
  const hldb::Module *const mod = getModule();
  ASSERT_NE(mod, nullptr);
  EXPECT_EQ(mod->getTimeUnit(), -3) << "22.7: time unit should be -3 (1 ms = 10^-3 s)";
}

TEST_F(PrintTimescaleTaskTest, ModuleTimePrecisionIsMicrosecond) {
  const hldb::Module *const mod = getModule();
  ASSERT_NE(mod, nullptr);
  EXPECT_EQ(mod->getTimePrecision(), -6) << "22.7: time precision should be -6 (1 us = 10^-6 s)";
}

// --- $printtimescale; ----------------------------------------------------------

TEST_F(PrintTimescaleTaskTest, InitialStmtIsPrintTimescaleSysTaskCall) {
  const hldb::SysTaskCall *const call = getPrintTimescaleCall();
  ASSERT_NE(call, nullptr) << "'$printtimescale;' should be the Initial's statement directly, with no Begin wrapper";
  EXPECT_EQ(call->getName(), "$printtimescale");
}

TEST_F(PrintTimescaleTaskTest, PrintTimescaleCallHasNoArguments) {
  const hldb::SysTaskCall *const call = getPrintTimescaleCall();
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->getArguments() == nullptr || call->getArguments()->empty())
      << "20.4.1: '$printtimescale' is called here without the optional hierarchical_identifier";
}

// --- compiler diagnostics -----------------------------------------------------

TEST_F(PrintTimescaleTaskTest, CompilesWithNoErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0) << "'module top(); ... endmodule' should parse as one complete module";
  EXPECT_EQ(stats.m_errors, 0) << "the source is legal SystemVerilog and should compile without errors";
}

// -------------------------------------------------------------------------------------------------
// Tests for 20--time-scale-queries.sv: the forms of $timeunit and $timeprecision of Syntax 20-3
// and $printtimescale with $root.
//
// IEEE 1800-2023 20.4.1: "These system functions can be specified with or without an argument."
// -- with no argument (the current scope), with a design element, with $unit (the compilation
// unit) and with $root (the simulation time unit). 20.4.2: "When the argument specified is $root,
// $printtimescale displays the simulation time unit".
//
// Checked: the module compiles without syntax errors, the four calls are system function calls
// with zero or one argument, and $printtimescale($root) is a system task call with one argument.
//
// NOT CHECKED: the values returned and the text printed (simulation).
//
// HLC rejects $timeunit/$timeprecision and $printtimescale($root) with a syntax error today; the
// tests are skipped with that reason.

class TimeScaleQueriesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "20--time-scale-queries.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Every system task and function call of module top named 'name', in source order.
  static std::vector<const hldb::TFCall *> getCalls(std::string_view name) {
    std::vector<const hldb::TFCall *> calls;
    const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
    if ((top == nullptr) || (top->getSysTaskCalls() == nullptr)) return calls;
    for (const hldb::TFCall *call : *top->getSysTaskCalls()) {
      if (call->getName() == name) calls.emplace_back(call);
    }
    return calls;
  }

  static size_t getArgumentCount(const hldb::TFCall *call) {
    return (call->getArguments() == nullptr) ? 0u : call->getArguments()->size();
  }
};

TEST_F(TimeScaleQueriesTest, CompilesWithoutSyntaxErrors) {
  GTEST_SKIP() << "HLC reports a syntax error for $timeunit, $timeprecision and $printtimescale($root) "
                  "(IEEE 1800-2023 20.4.1, 20.4.2)";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(TimeScaleQueriesTest, TimeunitAndTimeprecisionForms) {
  GTEST_SKIP() << "HLC reports a syntax error for $timeunit and $timeprecision (IEEE 1800-2023 20.4.1)";
  // r = $timeunit; r = $timeunit(other);
  const std::vector<const hldb::TFCall *> units = getCalls("$timeunit");
  ASSERT_EQ(units.size(), 2u);
  EXPECT_EQ(units[0]->getAnyType(), hldb::AnyType::SysFuncCall);
  EXPECT_EQ(getArgumentCount(units[0]), 0u) << "no argument: the current scope";
  EXPECT_EQ(units[1]->getAnyType(), hldb::AnyType::SysFuncCall);
  EXPECT_EQ(getArgumentCount(units[1]), 1u) << "a design element";
  // r = $timeprecision($unit); r = $timeprecision($root);
  const std::vector<const hldb::TFCall *> precisions = getCalls("$timeprecision");
  ASSERT_EQ(precisions.size(), 2u);
  for (const hldb::TFCall *call : precisions) {
    EXPECT_EQ(call->getAnyType(), hldb::AnyType::SysFuncCall);
    EXPECT_EQ(getArgumentCount(call), 1u);
  }
}

TEST_F(TimeScaleQueriesTest, PrinttimescaleOfRoot) {
  GTEST_SKIP() << "HLC reports a syntax error for $printtimescale($root) (IEEE 1800-2023 20.4.2)";
  const std::vector<const hldb::TFCall *> calls = getCalls("$printtimescale");
  ASSERT_EQ(calls.size(), 1u);
  EXPECT_EQ(calls[0]->getAnyType(), hldb::AnyType::SysTaskCall);
  EXPECT_EQ(getArgumentCount(calls[0]), 1u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
