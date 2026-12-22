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

// Tests for tests/YosysTestSuite/sva/basic05.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: labeled concurrent assertions, and an instance of a module that is not defined in this compilation.
// Checked:
//   - 'demo uut (...);' (line 4) names a module that is defined nowhere in the compilation, which is an error
//     (23.3.2): UnsupportedTypespec, at demo
//   - a_rw (line 13): clocked on posedge clock, with the property !(read && write) (16.14.1)
//   - a_wr: FAIL is not defined, so the `else branch is compiled (22.6): the assertion of line 17, clocked on
//     posedge clock, with the property write |=> ready (16.12.7)
//   - read, write and ready are logic variables; clock and ctrl are the two ports, in list order
// Not checked:
//   - The hierarchical names into uut (lines 9-11), which name objects of the undefined module
//
// Source under test (line numbers match the .sv file):
//    1  module top (input logic clock, ctrl);
//    2      logic read, write, ready;
//    3
//    4      demo uut (
//    5          .clock(clock),
//    6          .ctrl(ctrl)
//    7      );
//    8
//    9      assign read = uut.read;
//   10      assign write = uut.write;
//   11      assign ready = uut.ready;
//   12
//   13      a_rw: assert property ( @(posedge clock) !(read && write) );
//   14  `ifdef FAIL
//   15      a_wr: assert property ( @(posedge clock) write |-> ready );
//   16  `else
//   17      a_wr: assert property ( @(posedge clock) write |=> ready );
//   18  `endif
//   19  endmodule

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

namespace hlc {

class YosysTestSuiteBasic05SvTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "basic05.hlc"}); }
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

// 23.3.2: line 4, 'demo uut (...);' -- demo is not defined in this compilation.
TEST_F(YosysTestSuiteBasic05SvTest, ReportsUnsupportedTypespec) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("demo"), 4, 2), nullptr)
      << "23.3.2: the module demo instantiated at line 4 is not defined";
}

// 16.14.1: line 13, 'a_rw: assert property ( @(posedge clock) !(read && write) );'
TEST_F(YosysTestSuiteBasic05SvTest, AssertionReadWrite) {
  const hldb::Assert *const assertion = getAssertion("a_rw");
  ASSERT_NE(assertion, nullptr) << "16.14: the concurrent assertion labeled a_rw";
  expectClockedProperty(assertion, vpiNotOp);
}

// 22.6, 16.12.7: line 17, 'a_wr: assert property ( @(posedge clock) write |=> ready );' -- FAIL is not
// defined, so the `else branch is the one compiled.
TEST_F(YosysTestSuiteBasic05SvTest, AssertionWriteReadyTakesTheElseBranch) {
  const hldb::Assert *const assertion = getAssertion("a_wr");
  ASSERT_NE(assertion, nullptr) << "16.14: the concurrent assertion labeled a_wr";
  EXPECT_EQ(assertion->getStartLine(), 17u) << "22.6: FAIL is not defined, so a_wr is the one of the `else branch";
  expectClockedProperty(assertion, vpiNonOverlapImplyOp);
}

// 23.2.2.2, 6.11: line 1, 'module top (input logic clock, ctrl);' and line 2, 'logic read, write, ready;' --
// two ports and three variables.
TEST_F(YosysTestSuiteBasic05SvTest, Declarations) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  for (std::string_view name : {"read", "write", "ready"}) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '" << name << "' not found";
    const hldb::Typespec *const typespec = hldb::getTypespec(variable);
    ASSERT_NE(typespec, nullptr) << name;
    EXPECT_EQ(typespec->getAnyType(), hldb::AnyType::LogicTypespec) << "6.11: " << name << " is declared logic";
  }
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2.2: two ports";
  EXPECT_EQ(module->getPorts()->at(0)->getName(), std::string_view("clock")) << "23.2.2.2: port 0";
  EXPECT_EQ(module->getPorts()->at(1)->getName(), std::string_view("ctrl")) << "23.2.2.2: port 1";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
