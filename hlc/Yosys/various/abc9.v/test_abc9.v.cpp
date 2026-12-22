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

// Two small modules (IEEE 1800-2023 Sec 9.2.2.2, Sec 23.3.2.1):
//
//   module abc9_test027(output reg o);
//     initial o = 1'b0;
//     always @* o <= ~o;
//   endmodule
//   module abc9_test028(input i, output o);
//     unknown u(~i, o);   // line 8
//   endmodule
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2). unknown is not defined
// anywhere:
// - UnsupportedTypespec for unknown at line 8.
//
// Source: tests/Yosys/various/abc9.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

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

TEST_F(YosysAbc9VTest, ReportsUnsupportedTypespec) {
  // line 8: unknown u(~i, o);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("unknown"), 8, 1), nullptr)
      << "unknown at line 8";
}

TEST_F(YosysAbc9VTest, Test027OIsAVariable) {
  // line 1: output reg o;
  const hldb::Module *const module = getModule("abc9_test027");
  ASSERT_NE(module, nullptr);
  const hldb::Variable *const o = hldb::findByName<hldb::Variable>("o", module->getVariables());
  ASSERT_NE(o, nullptr) << "variable 'o' not found";
  EXPECT_EQ(hldb::getBitWidth(o).value_or(0), 1u);
}

TEST_F(YosysAbc9VTest, Test027Processes) {
  // line 2: initial o = 1'b0; lines 3-4: always @* o <= ~o; (a nonblocking assignment)
  const hldb::Module *const module = getModule("abc9_test027");
  ASSERT_NE(module, nullptr);
  ASSERT_NE(module->getProcesses(), nullptr);
  const hldb::Always *always = nullptr;
  bool initial = false;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() == hldb::AnyType::Initial) initial = true;
    if (process->getAnyType() == hldb::AnyType::Always) always = static_cast<const hldb::Always *>(process);
  }
  EXPECT_TRUE(initial) << "initial procedure not found";
  ASSERT_NE(always, nullptr) << "always procedure not found";
  const hldb::EventControl *const control = always->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "always @* has no event control";
  const hldb::Assignment *const assignment = control->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr);
  EXPECT_FALSE(assignment->getBlocking());
  const hldb::Operation *const negation = assignment->getRhs<hldb::Operation>();
  ASSERT_NE(negation, nullptr);
  EXPECT_EQ(negation->getOpType(), vpiBitNegOp);
}

TEST_F(YosysAbc9VTest, Test028InstanceU) {
  // line 8: unknown u(~i, o); connected by position.
  const hldb::Module *const module = getModule("abc9_test028");
  ASSERT_NE(module, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'u' not found";
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 2u);
  const hldb::Operation *const negation = instance->getArguments()->at(0)->getHighConn<hldb::Operation>();
  ASSERT_NE(negation, nullptr) << "the first connection is not ~i";
  EXPECT_EQ(negation->getOpType(), vpiBitNegOp);
  const hldb::Net *const o = hldb::findByName<hldb::Net>("o", module->getNets());
  ASSERT_NE(o, nullptr) << "net 'o' not found";
  EXPECT_EQ(hldb::getActual<hldb::Net>(instance->getArguments()->at(1)->getHighConn()), o);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
