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

// Tests for 20--system-calls-legal.sv: legal forms of the Clause 20 system tasks and functions.
//
// Checked: every call compiles without errors and is modeled as a system task call (statement or
// module item) or a system function call (in an expression) with its name and its arguments:
//   - 20.5, 20.6.2, 20.6.3, 20.7, 20.8, 20.9: calls in constant expressions (parameter values and a
//     packed range) -- "may be used in constant expressions, as specified in 11.2.1"
//   - 20.10.1: elaboration severity tasks as module items and in a generate block
//   - 20.4.2: $printtimescale with a design element and with $unit
//   - 20.7: $left on an associative array with an integral index type
//   - 20.8.2: the twelve functions of Table 20-4 that take one argument
//   - 20.9: $countbits with more than one control bit
//   - 20.11: the assertion control tasks of Syntax 20-12
//   - 20.15: the five stochastic analysis forms
//   - 20.16: a synchronous and an asynchronous PLA task
//   - 20.17: $system and $stacktrace called as a task and as a function
//
// NOT CHECKED: the values these calls return and their effect during simulation (HLC does not
// simulate or evaluate them).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/parameter.h>
#include <hldb/sys_func_call.h>
#include <hldb/sys_task_call.h>

#include <string_view>
#include <vector>

namespace hlc {

class SystemCallsLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "20--system-calls-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // Every system task and function call of module top named 'name', in source order.
  static std::vector<const hldb::TFCall *> getCalls(std::string_view name) {
    std::vector<const hldb::TFCall *> calls;
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getSysTaskCalls() == nullptr)) return calls;
    for (const hldb::TFCall *call : *top->getSysTaskCalls()) {
      if (call->getName() == name) calls.emplace_back(call);
    }
    return calls;
  }

  static size_t getArgumentCount(const hldb::TFCall *call) {
    return (call->getArguments() == nullptr) ? 0u : call->getArguments()->size();
  }

  // Checks that 'name' is called exactly once, as a task (statement) or as a function, with 'count'
  // arguments.
  static void expectCall(std::string_view name, hldb::AnyType type, size_t count) {
    const std::vector<const hldb::TFCall *> calls = getCalls(name);
    ASSERT_EQ(calls.size(), 1u) << name;
    EXPECT_EQ(calls[0]->getAnyType(), type) << name;
    EXPECT_EQ(getArgumentCount(calls[0]), count) << name;
  }

  // Checks that parameter 'name' of module top has a system function call 'function' as its value.
  static void expectParameterCall(std::string_view name, std::string_view function) {
    const hldb::Module *const top = getTop();
    ASSERT_NE(top, nullptr);
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(name, top->getParameters());
    ASSERT_NE(parameter, nullptr) << name;
    const hldb::SysFuncCall *const call = parameter->getExpr<hldb::SysFuncCall>();
    ASSERT_NE(call, nullptr) << name << " should have a system function call as its value";
    EXPECT_EQ(call->getName(), function);
    EXPECT_EQ(getArgumentCount(call), 1u) << function;
  }
};

TEST_F(SystemCallsLegalTest, CompilesWithoutErrors) {
  ASSERT_NE(getTop(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(SystemCallsLegalTest, ConversionFunctionsInConstantExpressions) {
  // 20.5: "These conversion system functions may be used in constant expressions"
  expectParameterCall("c_rtoi", "$rtoi");
  expectParameterCall("c_itor", "$itor");
  expectParameterCall("c_signed", "$signed");
}

TEST_F(SystemCallsLegalTest, BitsOfAFixedSizeTypeInADeclaration) {
  // 20.6.2: $bits on a fixed-size type "can be used in the declaration of other data types,
  // variables, or nets" -- here the packed range of 'w'.
  const std::vector<const hldb::TFCall *> calls = getCalls("$bits");
  ASSERT_EQ(calls.size(), 1u);
  EXPECT_EQ(calls[0]->getAnyType(), hldb::AnyType::SysFuncCall);
  EXPECT_EQ(getArgumentCount(calls[0]), 1u);
}

TEST_F(SystemCallsLegalTest, IsunboundedOfAParameter) {
  // 20.6.3: the argument of $isunbounded is a parameter name; P is $, Q is 5.
  expectParameterCall("c_unb", "$isunbounded");
  expectParameterCall("c_bnd", "$isunbounded");
}

TEST_F(SystemCallsLegalTest, QueryAndMathFunctionsInConstantExpressions) {
  // 20.7: a query function on a fixed-size array; 20.8: "The math system functions may be used in
  // constant expressions"; 20.9: bit vector functions with constant arguments.
  expectParameterCall("c_size", "$size");
  expectParameterCall("c_sqrt", "$sqrt");
  expectParameterCall("c_clog2", "$clog2");
  expectParameterCall("c_ones", "$countones");
}

TEST_F(SystemCallsLegalTest, ElaborationSeverityTasksOutsideProceduralCode) {
  // 20.10.1: "the elaboration severity system tasks shall be called outside procedural code and
  // their activation can be controlled by conditional generate constructs"
  const std::vector<const hldb::TFCall *> infos = getCalls("$info");
  ASSERT_EQ(infos.size(), 1u);
  EXPECT_EQ(infos[0]->getAnyType(), hldb::AnyType::SysTaskCall);
  EXPECT_EQ(getArgumentCount(infos[0]), 2u);
  ASSERT_NE(infos[0]->getParent(), nullptr);
  EXPECT_EQ(infos[0]->getParent()->getAnyType(), hldb::AnyType::Module) << "a module item";

  const std::vector<const hldb::TFCall *> warnings = getCalls("$warning");
  ASSERT_EQ(warnings.size(), 1u);
  EXPECT_EQ(warnings[0]->getAnyType(), hldb::AnyType::SysTaskCall);
  const hldb::GenBlock *const block = any_cast<hldb::GenBlock>(warnings[0]->getParent());
  ASSERT_NE(block, nullptr) << "$warning should be an item of the generate block";
  EXPECT_EQ(block->getName(), std::string_view("g"));
}

TEST_F(SystemCallsLegalTest, PrinttimescaleWithADesignElementAndUnit) {
  // 20.4.2: "When an argument is specified, $printtimescale displays the time unit and precision of
  // the design element passed to it."; the argument may also be $unit.
  const std::vector<const hldb::TFCall *> calls = getCalls("$printtimescale");
  ASSERT_EQ(calls.size(), 2u);
  for (const hldb::TFCall *call : calls) {
    EXPECT_EQ(call->getAnyType(), hldb::AnyType::SysTaskCall);
    EXPECT_EQ(getArgumentCount(call), 1u);
  }
}

TEST_F(SystemCallsLegalTest, TrigonometricAndHyperbolicFunctions) {
  // 20.8.2, Table 20-4: each takes one real argument and returns a real result.
  for (std::string_view name :
       {"$sin", "$cos", "$tan", "$asin", "$acos", "$atan", "$sinh", "$cosh", "$tanh", "$asinh", "$acosh", "$atanh"}) {
    expectCall(name, hldb::AnyType::SysFuncCall, 1u);
  }
}

TEST_F(SystemCallsLegalTest, CountbitsWithSeveralControlBits) {
  // 20.9: list_of_control_bits ::= control_bit { , control_bit }
  expectCall("$countbits", hldb::AnyType::SysFuncCall, 3u);
}

TEST_F(SystemCallsLegalTest, QueryFunctionOnAnIntegralAssociativeIndex) {
  // 20.7: "Use on associative array dimensions is restricted to index types with integral values."
  expectCall("$left", hldb::AnyType::SysFuncCall, 1u);
}

TEST_F(SystemCallsLegalTest, AssertionControlTasks) {
  // 20.11, Syntax 20-12: each task takes optional levels and scopes; $assertcontrol takes the
  // control type, the assertion and directive types, the levels and the scopes.
  for (std::string_view name : {"$asserton", "$assertpasson", "$assertpassoff", "$assertfailon", "$assertfailoff",
                                "$assertnonvacuouson", "$assertvacuousoff"}) {
    expectCall(name, hldb::AnyType::SysTaskCall, 0u);
  }
  expectCall("$assertoff", hldb::AnyType::SysTaskCall, 2u);
  expectCall("$assertkill", hldb::AnyType::SysTaskCall, 2u);
  expectCall("$assertcontrol", hldb::AnyType::SysTaskCall, 5u);
}

TEST_F(SystemCallsLegalTest, StochasticAnalysisTasksAndFunction) {
  // 20.15: $q_initialize, $q_add, $q_remove and $q_exam are tasks with four arguments; $q_full is a
  // function with two.
  expectCall("$q_initialize", hldb::AnyType::SysTaskCall, 4u);
  expectCall("$q_add", hldb::AnyType::SysTaskCall, 4u);
  expectCall("$q_remove", hldb::AnyType::SysTaskCall, 4u);
  expectCall("$q_full", hldb::AnyType::SysFuncCall, 2u);
  expectCall("$q_exam", hldb::AnyType::SysTaskCall, 4u);
}

TEST_F(SystemCallsLegalTest, ProgrammableLogicArrayTasks) {
  // 20.16, Syntax 20-16: $array_type$logic$format ( memory_identifier , input_terms , output_terms )
  expectCall("$async$and$array", hldb::AnyType::SysTaskCall, 3u);
  expectCall("$sync$nor$plane", hldb::AnyType::SysTaskCall, 3u);
}

TEST_F(SystemCallsLegalTest, SystemAndStacktraceAsTaskAndFunction) {
  // 20.17.1: "$system can be called as either a task or a function."; 20.17.2: "$stacktrace can be
  // called as either a task or a function."
  for (std::string_view name : {"$system", "$stacktrace"}) {
    const std::vector<const hldb::TFCall *> calls = getCalls(name);
    ASSERT_EQ(calls.size(), 2u) << name;
    EXPECT_EQ(calls[0]->getAnyType(), hldb::AnyType::SysTaskCall) << name;
    EXPECT_EQ(calls[1]->getAnyType(), hldb::AnyType::SysFuncCall) << name;
  }
  EXPECT_EQ(getArgumentCount(getCalls("$system")[0]), 1u);
  EXPECT_EQ(getArgumentCount(getCalls("$stacktrace")[0]), 0u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
