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

// Tests for tests/Yosys/various/abc9.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: two small modules: a procedure that reads and writes a variable, and an instance of an undefined
// module. Checked:
//   - 'unknown u(~i, o);' (line 8) names a module that is defined nowhere, which is an error (23.3.2):
//     UnsupportedTypespec, at unknown
//   - 'output reg o' (line 1) declares a 1-bit variable (23.2.2.3)
//   - abc9_test027 has an initial procedure and an 'always @* o <= ~o;' procedure, a nonblocking assignment of a
//     bitwise negation (9.2.2.2, 10.4.2)
//   - u is connected by position to ~i and to the net o (23.3.2.1)
//
// Source under test (line numbers match the .v file):
//    1  module abc9_test027(output reg o);
//    2  initial o = 1'b0;
//    3  always @*
//    4      o <= ~o;
//    5  endmodule
//    6
//    7  module abc9_test028(input i, output o);
//    8  unknown u(~i, o);
//    9  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysAbc9VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "abc9.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 23.3.2: line 8, 'unknown u(~i, o);' -- unknown is defined nowhere.
TEST_F(YosysAbc9VTest, ReportsUnsupportedTypespec) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("unknown"), 8, 1), nullptr)
      << "23.3.2: the module unknown instantiated at line 8 is not defined";
}

// 23.2.2.3: line 1, 'module abc9_test027(output reg o);'
TEST_F(YosysAbc9VTest, Test027OIsAVariable) {
  const hldb::Module *const module = getModule("abc9_test027");
  ASSERT_NE(module, nullptr) << "module 'abc9_test027' not found";
  const hldb::Variable *const o = hldb::findByName<hldb::Variable>("o", module->getVariables());
  ASSERT_NE(o, nullptr) << "23.2.2.3: o is declared with the data type reg, so it is a variable";
  EXPECT_EQ(hldb::getBitWidth(o).value_or(0), 1u) << "6.11.2: a reg without a range is 1 bit";
}

// 9.2.1, 9.2.2.2: line 2, 'initial o = 1'b0;'; lines 3-4, 'always @* o <= ~o;' (a nonblocking assignment).
TEST_F(YosysAbc9VTest, Test027Processes) {
  const hldb::Module *const module = getModule("abc9_test027");
  ASSERT_NE(module, nullptr) << "module 'abc9_test027' not found";
  ASSERT_NE(module->getProcesses(), nullptr);
  const hldb::Always *always = nullptr;
  bool initial = false;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() == hldb::AnyType::Initial) initial = true;
    if (process->getAnyType() == hldb::AnyType::Always) always = static_cast<const hldb::Always *>(process);
  }
  EXPECT_TRUE(initial) << "9.2.1: the initial procedure of line 2";
  ASSERT_NE(always, nullptr) << "9.2.2.2: the always procedure of lines 3-4";
  const hldb::EventControl *const control = always->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2.2: always @* has an event control";
  const hldb::Assignment *const assignment = control->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr) << "the statement of the event control is 'o <= ~o;'";
  EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
  const hldb::Operation *const negation = assignment->getRhs<hldb::Operation>();
  ASSERT_NE(negation, nullptr) << "the rhs is ~o";
  EXPECT_EQ(negation->getOpType(), vpiBitNegOp) << "11.4.8: ~ is the bitwise negation";
}

// 23.3.2.1: line 8, 'unknown u(~i, o);' -- connected by position.
TEST_F(YosysAbc9VTest, Test028InstanceU) {
  const hldb::Module *const module = getModule("abc9_test028");
  ASSERT_NE(module, nullptr) << "module 'abc9_test028' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'u' not found";
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.1: two connections by position";
  const hldb::Operation *const negation = instance->getArguments()->at(0)->getHighConn<hldb::Operation>();
  ASSERT_NE(negation, nullptr) << "23.3.2.1: position 0 connects the expression ~i";
  EXPECT_EQ(negation->getOpType(), vpiBitNegOp) << "11.4.8: ~ is the bitwise negation";
  const hldb::Net *const o = hldb::findByName<hldb::Net>("o", module->getNets());
  ASSERT_NE(o, nullptr) << "net 'o' not found";
  EXPECT_EQ(hldb::getActual<hldb::Net>(instance->getArguments()->at(1)->getHighConn()), o)
      << "23.3.2.1: position 1 connects the net o";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
