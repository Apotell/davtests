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

// Diagnostics of hello_tf.v (Icarus/vpi/hello_tf): each event HLC logs for this file and the rule behind it.
//
// UserDefinedSystfTest (36--user-defined-systf.hlc) covers user-defined system task and system
// function calls (Clause 36) in a source whose calls are read through the HLDB model and the VPI.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_obj.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_func_call.h>
#include <hldb/sys_task_call.h>
#include <hldb/vpi_hldb.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <iterator>
#include <string_view>
#include <vector>

namespace hlc {

class VpiHelloTfTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "hello_tf.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// No system task or function of this name is defined in the compilation. It would be provided
// by a VPI application (IEEE 1800-2023 36.7, 38.36), and none is loaded, so each call is reported.
TEST_F(VpiHelloTfTest, ReportsUndefinedSystemTasks) {
  // line 45: $my_hello;
  EXPECT_NE(findEvent(EventType::UndefinedSystemFunction, "my_hello", 45, 6), nullptr);
}

// -------------------------------------------------------------------------------------------------
// Tests for 36--user-defined-systf.sv: user-defined system task and system function calls, read
// through the HLDB model and through the VPI (Clause 36, PLI/VPI overview).
//
// Checked:
//   - 36.3: user-defined system task and system function names start with '$' and go on with
//     letters, digits, '_' and '$'; they are case sensitive and every character is significant.
//   - 36.4: the task/function arguments of a call ($get_vector has two).
//   - 36.5: a user-defined system task is used where a void function can be (a statement), a
//     user-defined system function where a function can be (an expression); in the VPI object
//     model (37.42) they are a sys task call and a sys func call.
//   - 36.10.1: vpi_chk_error() returns 0 after a VPI call that succeeded.
//
// NOT CHECKED: which VPI calls are errors that make vpi_chk_error() return nonzero (38.2 and 38.6
// name only calls on protected objects, which HLC does not have); registering a PLI application (vpi_register_systf,
// vlog_startup_routines), the sizetf/compiletf/calltf routines, simulation callbacks and the compatibility modes
// of 36.12; they need a simulator that loads PLI applications. A call to a system task that no PLI application defines
// is not checked either way here.

namespace {
// Releases every handle it holds when it goes out of scope (IEEE 1800-2023 38.36).
class HandleScope final {
 public:
  HandleScope() = default;
  HandleScope(const HandleScope &) = delete;
  HandleScope &operator=(const HandleScope &) = delete;
  ~HandleScope() {
    for (vpiHandle handle : m_handles) vpi_release_handle(handle);
  }

  vpiHandle keep(vpiHandle handle) {
    if (handle != nullptr) m_handles.emplace_back(handle);
    return handle;
  }

 private:
  std::vector<vpiHandle> m_handles;
};

std::string_view getString(int32_t property, vpiHandle handle) {
  const char *const text = vpi_get_str(property, handle);
  return (text == nullptr) ? std::string_view() : std::string_view(text);
}

std::vector<vpiHandle> iterate(HandleScope &scope, int32_t type, vpiHandle ref) {
  std::vector<vpiHandle> result;
  vpiHandle iterator = scope.keep(vpi_iterate(type, ref));
  if (iterator == nullptr) return result;
  while (vpiHandle object = vpi_scan(iterator)) result.emplace_back(scope.keep(object));
  return result;
}
}  // namespace

class UserDefinedSystfTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "36--user-defined-systf.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // The statements of the begin block of top's initial procedure, in source order.
  static std::vector<const hldb::Any *> getStatements() {
    std::vector<const hldb::Any *> statements;
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr)) return statements;
    for (const hldb::Process *process : *top->getProcesses()) {
      const hldb::Initial *const initial = any_cast<hldb::Initial>(process);
      if (initial == nullptr) continue;
      const hldb::Begin *const block = initial->getStmt<hldb::Begin>();
      if ((block == nullptr) || (block->getStmts() == nullptr)) continue;
      for (const hldb::Any *statement : *block->getStmts()) statements.emplace_back(statement);
    }
    return statements;
  }

  // The statement at 'index' of the initial block as a system task call, or null.
  static const hldb::SysTaskCall *getTaskCall(size_t index) {
    const std::vector<const hldb::Any *> statements = getStatements();
    return (index < statements.size()) ? any_cast<hldb::SysTaskCall>(statements[index]) : nullptr;
  }

  static size_t getArgumentCount(const hldb::TFCall *call) {
    return (call->getArguments() == nullptr) ? 0u : call->getArguments()->size();
  }

  // The handle of module top, reached through the design's vpiAllModules iteration.
  vpiHandle getTopHandle(HandleScope &handles) {
    vpiHandle design = handles.keep(NewVpiHandle(m_design));
    for (vpiHandle module : iterate(handles, vpiAllModules, design)) {
      if (getString(vpiDefName, module) == std::string_view("top")) return module;
    }
    return nullptr;
  }
};

// 36.3: "The first character of the name shall be the dollar sign ($). The remaining characters
// shall be letters, digits, the underscore character (_), or the dollar sign ($)." The initial
// block holds the seven calls in source order, each with its own name.
TEST_F(UserDefinedSystfTest, NamesOfTheCalls) {
  const std::vector<const hldb::Any *> statements = getStatements();
  ASSERT_EQ(statements.size(), 7u);
  const std::string_view names[] = {"$get_vector",
                                    "$my_task",
                                    "$My_Task",
                                    "$my$task_2",
                                    "$user_defined_system_task_with_a_very_long_name_0123456789_a",
                                    "$user_defined_system_task_with_a_very_long_name_0123456789_b"};
  for (size_t i = 0; i < std::size(names); ++i) {
    const hldb::SysTaskCall *const call = getTaskCall(i);
    ASSERT_NE(call, nullptr) << names[i] << " should be a system task call";
    EXPECT_EQ(call->getName(), names[i]);
  }
}

// 36.3: "Uppercase and lowercase letters shall be considered to be unique -- the name is case
// sensitive." and "The name can be any size, and all characters are significant." $my_task and
// $My_Task, and the two long names that differ only in their last character, are distinct.
TEST_F(UserDefinedSystfTest, NamesAreCaseSensitiveAndFullySignificant) {
  const hldb::SysTaskCall *const lower = getTaskCall(1);
  const hldb::SysTaskCall *const upper = getTaskCall(2);
  ASSERT_NE(lower, nullptr);
  ASSERT_NE(upper, nullptr);
  EXPECT_NE(lower, upper);
  EXPECT_NE(lower->getName(), upper->getName());
  const hldb::SysTaskCall *const longA = getTaskCall(4);
  const hldb::SysTaskCall *const longB = getTaskCall(5);
  ASSERT_NE(longA, nullptr);
  ASSERT_NE(longB, nullptr);
  EXPECT_NE(longA, longB);
  EXPECT_NE(longA->getName(), longB->getName());
}

// 36.4: "In the following example, the user-defined system task $get_vector has two arguments:
// $get_vector("test_vector.pat", input_bus);" -- a string literal and a reference to input_bus.
TEST_F(UserDefinedSystfTest, TaskFunctionArguments) {
  const hldb::SysTaskCall *const getVector = getTaskCall(0);
  ASSERT_NE(getVector, nullptr);
  ASSERT_EQ(getArgumentCount(getVector), 2u);
  const hldb::Constant *const file = getVector->getArguments()->at(0)->getHighConn<hldb::Constant>();
  ASSERT_NE(file, nullptr) << "the first argument is the string literal";
  EXPECT_EQ(file->getConstType(), vpiStringConst);
  EXPECT_EQ(file->getValue(), std::string_view("test_vector.pat"));
  const hldb::RefObj *const bus = getVector->getArguments()->at(1)->getHighConn<hldb::RefObj>();
  ASSERT_NE(bus, nullptr) << "the second argument is a reference to input_bus";
  EXPECT_EQ(bus->getName(), std::string_view("input_bus"));

  const hldb::SysTaskCall *const myTask = getTaskCall(1);
  ASSERT_NE(myTask, nullptr);
  EXPECT_EQ(getArgumentCount(myTask), 0u) << "$my_task is called without arguments";
  const hldb::SysTaskCall *const myTask2 = getTaskCall(3);
  ASSERT_NE(myTask2, nullptr);
  ASSERT_EQ(getArgumentCount(myTask2), 1u);
  const hldb::RefObj *const x = myTask2->getArguments()->at(0)->getHighConn<hldb::RefObj>();
  ASSERT_NE(x, nullptr);
  EXPECT_EQ(x->getName(), std::string_view("x"));
}

// 36.5: "A user-defined system function can be used in the same places a SystemVerilog function
// can be used" -- here the right-hand side of "x = $my_func(2);", with one argument.
TEST_F(UserDefinedSystfTest, SystemFunctionInAnExpression) {
  const std::vector<const hldb::Any *> statements = getStatements();
  ASSERT_EQ(statements.size(), 7u);
  const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(statements[6]);
  ASSERT_NE(assignment, nullptr);
  const hldb::SysFuncCall *const call = assignment->getRhs<hldb::SysFuncCall>();
  ASSERT_NE(call, nullptr) << "the right-hand side should be a system function call";
  EXPECT_EQ(call->getName(), std::string_view("$my_func"));
  ASSERT_EQ(getArgumentCount(call), 1u);
  const hldb::Constant *const two = call->getArguments()->at(0)->getHighConn<hldb::Constant>();
  ASSERT_NE(two, nullptr);
  EXPECT_EQ(two->getDecompile(), std::string_view("2"));
}

// 36.5 and 37.42 through the VPI: the six system tasks are vpiSysTaskCall statements of the
// begin block and the system function is a vpiSysFuncCall, the vpiRhs of the assignment; each
// call carries its name in vpiName.
TEST_F(UserDefinedSystfTest, VpiCallTypesAndNames) {
  HandleScope handles;
  vpiHandle top = getTopHandle(handles);
  ASSERT_NE(top, nullptr);
  const std::vector<vpiHandle> processes = iterate(handles, vpiProcess, top);
  ASSERT_EQ(processes.size(), 1u);
  EXPECT_EQ(vpi_get(vpiType, processes[0]), vpiInitial);
  vpiHandle block = handles.keep(vpi_handle(vpiStmt, processes[0]));
  ASSERT_NE(block, nullptr);
  EXPECT_EQ(vpi_get(vpiType, block), vpiBegin);
  const std::vector<vpiHandle> statements = iterate(handles, vpiStmt, block);
  ASSERT_EQ(statements.size(), 7u);
  const std::string_view names[] = {"$get_vector",
                                    "$my_task",
                                    "$My_Task",
                                    "$my$task_2",
                                    "$user_defined_system_task_with_a_very_long_name_0123456789_a",
                                    "$user_defined_system_task_with_a_very_long_name_0123456789_b"};
  for (size_t i = 0; i < std::size(names); ++i) {
    EXPECT_EQ(vpi_get(vpiType, statements[i]), vpiSysTaskCall) << names[i];
    EXPECT_EQ(getString(vpiName, statements[i]), names[i]);
  }
  EXPECT_EQ(vpi_get(vpiType, statements[6]), vpiAssignment);
  vpiHandle rhs = handles.keep(vpi_handle(vpiRhs, statements[6]));
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(vpi_get(vpiType, rhs), vpiSysFuncCall);
  EXPECT_EQ(getString(vpiName, rhs), std::string_view("$my_func"));
}

// 38.2: "If the previous call to a VPI routine did not result in an error, then vpi_chk_error()
// shall return 0 (false)." A NULL error_info_p is allowed ("If the error information is not
// needed, a NULL can be passed to the routine.").
TEST_F(UserDefinedSystfTest, VpiChkErrorAfterASuccessfulCall) {
  HandleScope handles;
  vpiHandle top = getTopHandle(handles);
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(vpi_get(vpiType, top), vpiModule);
  EXPECT_EQ(vpi_chk_error(nullptr), 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
