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

// Tests for tests/YosysTestSuite/various/abc9.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: two small modules: a procedure that reads and writes a variable, and instances of undefined modules.
// Checked:
//   - 23.3.2: lines 9-10, 'unknown u(~i, w);' and 'unknown2 u2(w, o);' name modules defined nowhere:
//     UnsupportedTypespec, at unknown and unknown2
//   - 23.2.2.3: line 1, 'output reg o' declares a 1-bit variable
//   - 9.2.1, 10.4.2: abc9_test027 has an initial procedure and an 'always @* o <= ~o;' procedure, a nonblocking
//     assignment of a bitwise negation
//   - 23.3.2.1: u connects ~i and the net w by position, u2 the nets w and o
//
// Source under test (line numbers match the .v file):
//    1  module abc9_test027(output reg o);
//    2  initial o = 1'b0;
//    3  always @*
//    4      o <= ~o;
//    5  endmodule
//    6
//    7  module abc9_test028(input i, output o);
//    8  wire w;
//    9  unknown u(~i, w);
//   10  unknown2 u2(w, o);
//   11  endmodule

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
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestSuiteAbc9Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "abc9.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  // The connection of instance 'instance' to the port named 'formal' (a connection by name).
  static const hldb::NamedArgument *getArgument(const hldb::RefInstance *instance, std::string_view formal) {
    if (instance->getArguments() == nullptr) return nullptr;
    for (const hldb::NamedArgument *const argument : *instance->getArguments()) {
      const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
      if ((low != nullptr) && (low->getName() == formal)) return argument;
    }
    return nullptr;
  }
};

// 23.3.2: line 9, 'unknown u(~i, w);', line 10, 'unknown2 u2(w, o);' -- neither module is defined.
TEST_F(YosysTestSuiteAbc9Test, ReportsUnsupportedTypespec) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"unknown", 9, 1},
      {"unknown2", 10, 1},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, e.m_name, e.m_line, e.m_column), nullptr)
        << "23.3.2: the module " << e.m_name << " instantiated at line " << e.m_line << " is not defined";
  }
}

// 23.2.2.3: line 1, 'module abc9_test027(output reg o);'
TEST_F(YosysTestSuiteAbc9Test, Test027OIsAVariable) {
  const hldb::Module *const module = getModule("abc9_test027");
  ASSERT_NE(module, nullptr) << "23.2: module 'abc9_test027' not found";
  const hldb::Variable *const o = hldb::findByName<hldb::Variable>("o", module->getVariables());
  ASSERT_NE(o, nullptr) << "23.2.2.3: o is declared with the data type reg, so it is a variable";
  EXPECT_EQ(hldb::getBitWidth(o).value_or(0), 1u) << "6.11.2: a reg without a range is 1 bit";
}

// 9.2.1, 9.2.2.2: line 2, 'initial o = 1'b0;'; lines 3-4, 'always @* o <= ~o;' (a nonblocking assignment).
TEST_F(YosysTestSuiteAbc9Test, Test027Processes) {
  const hldb::Module *const module = getModule("abc9_test027");
  ASSERT_NE(module, nullptr) << "23.2: module 'abc9_test027' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: abc9_test027 has no procedure";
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
  ASSERT_NE(assignment, nullptr) << "9.4.2.2: the statement of the event control is 'o <= ~o;'";
  EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
  const hldb::Operation *const negation = assignment->getRhs<hldb::Operation>();
  ASSERT_NE(negation, nullptr) << "10.4.2: the rhs is ~o";
  EXPECT_EQ(negation->getOpType(), vpiBitNegOp) << "11.4.8: ~ is the bitwise negation";
}

// 23.3.2.1: line 9, 'unknown u(~i, w);' -- connected by position.
TEST_F(YosysTestSuiteAbc9Test, Test028InstanceU) {
  const hldb::Module *const module = getModule("abc9_test028");
  ASSERT_NE(module, nullptr) << "23.2: module 'abc9_test028' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u' not found";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.1: two connections by position";
  const hldb::Operation *const negation = instance->getArguments()->at(0)->getHighConn<hldb::Operation>();
  ASSERT_NE(negation, nullptr) << "23.3.2.1: position 0 connects the expression ~i";
  EXPECT_EQ(negation->getOpType(), vpiBitNegOp) << "11.4.8: ~ is the bitwise negation";
  const hldb::Net *const w = hldb::findByName<hldb::Net>("w", module->getNets());
  ASSERT_NE(w, nullptr) << "6.7: net 'w' not found";
  EXPECT_EQ(hldb::getActual<hldb::Net>(instance->getArguments()->at(1)->getHighConn()), w)
      << "23.3.2.1: position 1 connects the net w";
}

// 23.3.2.1: line 10, 'unknown2 u2(w, o);' -- the net w and the output net o, by position.
TEST_F(YosysTestSuiteAbc9Test, Test028InstanceU2) {
  const hldb::Module *const module = getModule("abc9_test028");
  ASSERT_NE(module, nullptr) << "23.2: module 'abc9_test028' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u2", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u2' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u2' names no definition";
  EXPECT_EQ(type->getName(), std::string_view("unknown2")) << "23.3.2: u2 is an instance of unknown2";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u2 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.1: 2 connections by position";
  {
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("w", module->getNets());
    ASSERT_NE(expected, nullptr) << "'w' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(instance->getArguments()->at(0)->getHighConn()), expected)
        << "23.3.2.1: position 0 of u2 connects the net w";
  }
  {
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("o", module->getNets());
    ASSERT_NE(expected, nullptr) << "'o' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(instance->getArguments()->at(1)->getHighConn()), expected)
        << "23.3.2.1: position 1 of u2 connects the net o";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
