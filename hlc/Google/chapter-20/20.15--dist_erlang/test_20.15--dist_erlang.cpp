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

// Tests for 20.15--dist_erlang.sv (tags: 20.15)
//   module top();
//   initial begin
//   	integer seed = 1234;
//   	$display("%d", $dist_erlang(seed,  3, 100));
//   end
//   endmodule
//
// IEEE 1800-2023 Sec 20.15, "Probabilistic distribution functions":
// "function integer $dist_erlang (inout integer seed, input integer k,
// input integer mean);" -- returns a pseudo-random number with an Erlang
// distribution, updating seed by reference and taking the shape parameter
// (k) and mean as its second and third arguments.
//
// Checked:
//   - design has module "top" with exactly 1 process, and it is an Initial
//   - the Initial's body is a Begin (from the explicit "begin ... end")
//     wrapping exactly 1 variable and 1 statement
//   - the variable is "seed": IntegerTypespec (signed), initial value
//     Constant unsigned int "1234"
//   - the statement is a SysTaskCall named "$display" with exactly 2
//     arguments: a Constant string "%d" and a SysFuncCall named
//     "$dist_erlang"
//   - the "$dist_erlang" SysFuncCall has exactly 3 arguments: a RefObj
//     "seed" resolving to the Variable "seed", a Constant unsigned int "3"
//     (k), and a Constant unsigned int "100" (mean)
//   - compiler reports zero errors
//
// NOT CHECKED: runtime effects (the actual pseudo-random value returned by
// $dist_erlang) cannot be observed -- HLC is a compiler/elaborator with no
// simulation capability, so no execution ever happens for this test to
// check, matching the .hlc file's own note that this is a parsing, not
// simulation, test.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/integer_typespec.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_func_call.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class DistErlangFunctionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "20.15--dist_erlang.hlc"}); }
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

  static const hldb::Begin *getInitialBody() {
    const hldb::Initial *const init = getInitialProcess();
    if (init == nullptr) {
      return nullptr;
    }
    return init->getStmt<hldb::Begin>();
  }

  static const hldb::Variable *getSeedVariable() {
    const hldb::Begin *const body = getInitialBody();
    if (body == nullptr || body->getVariables() == nullptr) {
      return nullptr;
    }
    return hldb::findByName<hldb::Variable>("seed", body->getVariables());
  }

  static const hldb::SysTaskCall *getDisplayCall() {
    const hldb::Begin *const body = getInitialBody();
    if (body == nullptr || body->getStmts() == nullptr || body->getStmts()->empty()) {
      return nullptr;
    }
    return any_cast<hldb::SysTaskCall>(body->getStmts()->at(0));
  }

  static const hldb::SysFuncCall *getDistErlangCall() {
    const hldb::SysTaskCall *const display = getDisplayCall();
    if (display == nullptr || display->getArguments() == nullptr || display->getArguments()->size() < 2u) {
      return nullptr;
    }
    const hldb::NamedArgument *const arg1 = display->getArguments()->at(1);
    if (arg1 == nullptr) return nullptr;
    return arg1->getHighConn<hldb::SysFuncCall>();
  }
};

// --- module / initial process ------------------------------------------------

TEST_F(DistErlangFunctionTest, ModuleExists) { EXPECT_NE(getModule(), nullptr); }

TEST_F(DistErlangFunctionTest, ModuleHasOneInitialProcess) {
  const hldb::Module *const mod = getModule();
  ASSERT_NE(mod, nullptr);
  ASSERT_NE(mod->getProcesses(), nullptr);
  EXPECT_EQ(mod->getProcesses()->size(), 1u);
  EXPECT_NE(getInitialProcess(), nullptr);
}

TEST_F(DistErlangFunctionTest, InitialBodyIsBeginWithOneVariableAndOneStmt) {
  const hldb::Begin *const body = getInitialBody();
  ASSERT_NE(body, nullptr) << "'initial begin ... end' should wrap the body in a Begin";
  ASSERT_NE(body->getVariables(), nullptr);
  EXPECT_EQ(body->getVariables()->size(), 1u) << "'integer seed = 1234;' is the only variable declaration";
  ASSERT_NE(body->getStmts(), nullptr);
  EXPECT_EQ(body->getStmts()->size(), 1u) << "'$display(...);' is the only statement";
}

// --- integer seed = 1234; ------------------------------------------------------

TEST_F(DistErlangFunctionTest, SeedIsSignedIntegerVariable) {
  const hldb::Variable *const seed = getSeedVariable();
  ASSERT_NE(seed, nullptr) << "'seed' should be a Variable";
  EXPECT_EQ(seed->getName(), "seed");
  const hldb::RefTypespec *const ref = seed->getTypespec<hldb::RefTypespec>();
  ASSERT_NE(ref, nullptr);
  const hldb::IntegerTypespec *const ts = ref->getActual<hldb::IntegerTypespec>();
  ASSERT_NE(ts, nullptr) << "'integer seed' should have an IntegerTypespec";
  EXPECT_TRUE(ts->getSigned());
}

TEST_F(DistErlangFunctionTest, SeedHasInitialValue1234) {
  const hldb::Variable *const seed = getSeedVariable();
  ASSERT_NE(seed, nullptr);
  const hldb::Constant *const init = seed->getExpr<hldb::Constant>();
  ASSERT_NE(init, nullptr) << "'= 1234' should be a Constant";
  EXPECT_EQ(init->getConstType(), vpiIntConst);
  EXPECT_EQ(init->getDecompile(), "1234");
}

// --- $display("%d", $dist_erlang(seed, 3, 100)); --------------------------------

TEST_F(DistErlangFunctionTest, StmtIsDisplaySysTaskCall) {
  const hldb::SysTaskCall *const call = getDisplayCall();
  ASSERT_NE(call, nullptr) << "'$display(...)' should be a SysTaskCall";
  EXPECT_EQ(call->getName(), "$display");
}

TEST_F(DistErlangFunctionTest, DisplayCallHasFormatAndDistErlangArgument) {
  const hldb::SysTaskCall *const call = getDisplayCall();
  ASSERT_NE(call, nullptr);
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 2u);

  const hldb::NamedArgument *const arg0 = call->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  const hldb::Constant *const fmt = arg0->getHighConn<hldb::Constant>();
  ASSERT_NE(fmt, nullptr) << "'\"%d\"' should be a Constant";
  EXPECT_EQ(fmt->getConstType(), vpiStringConst);
  EXPECT_EQ(fmt->getDecompile(), "\"%d\"");

  EXPECT_NE(getDistErlangCall(), nullptr) << "'$dist_erlang(...)' should be a SysFuncCall";
}

TEST_F(DistErlangFunctionTest, DistErlangCallIsNamedCorrectly) {
  const hldb::SysFuncCall *const call = getDistErlangCall();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), "$dist_erlang");
}

TEST_F(DistErlangFunctionTest, DistErlangCallHasSeedKAndMeanArguments) {
  const hldb::SysFuncCall *const call = getDistErlangCall();
  ASSERT_NE(call, nullptr);
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 3u)
      << "20.15: '$dist_erlang' takes an inout seed and input k, mean arguments";

  const hldb::NamedArgument *const arg0 = call->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  const hldb::RefObj *const seedArg = arg0->getHighConn<hldb::RefObj>();
  ASSERT_NE(seedArg, nullptr) << "'seed' should be a RefObj";
  EXPECT_EQ(seedArg->getName(), "seed");
  EXPECT_EQ(seedArg->getActual<hldb::Variable>(), getSeedVariable());

  const hldb::NamedArgument *const arg1 = call->getArguments()->at(1);
  ASSERT_NE(arg1, nullptr);
  const hldb::Constant *const k = arg1->getHighConn<hldb::Constant>();
  ASSERT_NE(k, nullptr) << "'3' should be a Constant";
  EXPECT_EQ(k->getConstType(), vpiIntConst);
  EXPECT_EQ(k->getDecompile(), "3");

  const hldb::NamedArgument *const arg2 = call->getArguments()->at(2);
  ASSERT_NE(arg2, nullptr);
  const hldb::Constant *const mean = arg2->getHighConn<hldb::Constant>();
  ASSERT_NE(mean, nullptr) << "'100' should be a Constant";
  EXPECT_EQ(mean->getConstType(), vpiIntConst);
  EXPECT_EQ(mean->getDecompile(), "100");
}

// IEEE 1800-2023 Sec 6.21: a variable declared with an initializer in a static task, function or
// procedural block needs an explicit static (or automatic) keyword, to show whether the
// initialization runs once or on every entry.
TEST_F(DistErlangFunctionTest, StaticInitializerNeedsExplicitLifetime) {
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, "seed", 20, 10), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
