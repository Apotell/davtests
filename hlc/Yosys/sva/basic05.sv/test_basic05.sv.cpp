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

// Labeled concurrent assertions in a module with an instance of an undefined module (IEEE 1800-2023
// Sec 16.14, Sec 23.3.2):
//
//   module top (input logic clock, ctrl);
//     logic read, write, ready;
//     demo uut (.clock(clock), .ctrl(ctrl));                      // line 4
//     assign read = uut.read; assign write = uut.write; assign ready = uut.ready;
//     a_rw: assert property ( @(posedge clock) !(read && write) );   // line 13
//   `ifdef FAIL
//     a_wr: assert property ( @(posedge clock) write |-> ready );
//   `else
//     a_wr: assert property ( @(posedge clock) write |=> ready );    // line 17: FAIL is not defined
//   `endif
//   endmodule
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for demo at line 4.
// The hierarchical names into uut name objects of the undefined module; they are not checked.
//
// Source: tests/Yosys/sva/basic05.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assert_stmt.h>
#include <hldb/concurrent_assertions.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/property_spec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysBasic05SvTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "basic05.sv.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
  static const hldb::Assert *getAssertion(std::string_view name) {
    const hldb::Module *const module = getTop();
    if ((module == nullptr) || (module->getConcurrentAssertions() == nullptr)) return nullptr;
    for (const hldb::ConcurrentAssertions *const assertion : *module->getConcurrentAssertions()) {
      if (assertion->getName() == name) return any_cast<hldb::Assert>(assertion);
    }
    return nullptr;
  }
  // The property of 'assertion': clocked on posedge clock, with a property expression of 'opType'.
  static void expectClockedProperty(const hldb::Assert *assertion, int32_t opType) {
    const hldb::PropertySpec *const spec = assertion->getProperty<hldb::PropertySpec>();
    ASSERT_NE(spec, nullptr);
    const hldb::Operation *const clock = spec->getClockingEvent<hldb::Operation>();
    ASSERT_NE(clock, nullptr);
    EXPECT_EQ(clock->getOpType(), vpiPosedgeOp);
    const hldb::Operation *const expr = spec->getPropertyExpr<hldb::Operation>();
    ASSERT_NE(expr, nullptr);
    EXPECT_EQ(expr->getOpType(), opType);
  }
};

TEST_F(YosysBasic05SvTest, ReportsUnsupportedTypespec) {
  // line 4: demo uut (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("demo"), 4, 2), nullptr) << "demo at line 4";
}

TEST_F(YosysBasic05SvTest, AssertionReadWrite) {
  // line 13: a_rw: assert property ( @(posedge clock) !(read && write) );
  const hldb::Assert *const assertion = getAssertion("a_rw");
  ASSERT_NE(assertion, nullptr) << "assertion 'a_rw' not found";
  expectClockedProperty(assertion, vpiNotOp);
}

TEST_F(YosysBasic05SvTest, AssertionWriteReadyTakesTheElseBranch) {
  // line 17: a_wr: assert property ( @(posedge clock) write |=> ready ); FAIL is not defined.
  const hldb::Assert *const assertion = getAssertion("a_wr");
  ASSERT_NE(assertion, nullptr) << "assertion 'a_wr' not found";
  EXPECT_EQ(assertion->getStartLine(), 17u);
  expectClockedProperty(assertion, vpiNonOverlapImplyOp);
}

TEST_F(YosysBasic05SvTest, Declarations) {
  // module top (input logic clock, ctrl); logic read, write, ready;
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  for (std::string_view name : {"read", "write", "ready"}) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '" << name << "' not found";
    const hldb::Typespec *const typespec = hldb::getTypespec(variable);
    ASSERT_NE(typespec, nullptr) << name;
    EXPECT_EQ(typespec->getAnyType(), hldb::AnyType::LogicTypespec) << name;
  }
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 2u);
  EXPECT_EQ(module->getPorts()->at(0)->getName(), std::string_view("clock"));
  EXPECT_EQ(module->getPorts()->at(1)->getName(), std::string_view("ctrl"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
