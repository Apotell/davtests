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

// A property declaration and a concurrent assertion in a program (IEEE 1800-2023 Sec 24.3, Clause 16):
//
//   program test (input logic clk, input logic req, input logic gnt);
//     property p_req_gnt;
//       @(posedge clk) req |-> ##1 gnt;
//     endproperty
//     a_req_gnt: assert property (p_req_gnt);
//   endprogram
//
// The source is legal: it shall compile without errors. A concurrent assertion is a program item
// (Syntax 24-1, concurrent_assertion_item). The property is clocked on posedge clk (Sec 16.16) and
// its body is an overlapping implication (Sec 16.12.7) whose consequent is a one-cycle delay (Sec 16.7).
// The labeled assertion instantiates the named property (Sec 16.12). The clocking event of a property
// spec is an expression (Sec 37.52).
//
// Source: tests/Google/chapter-24/24.3--program_concurrent_assertion.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assert_stmt.h>
#include <hldb/concurrent_assertions.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/program.h>
#include <hldb/property_decl.h>
#include <hldb/property_inst.h>
#include <hldb/property_spec.h>
#include <hldb/ref_obj.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramConcurrentAssertionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_concurrent_assertion.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  static const hldb::PropertyDecl *getPropertyDecl() {
    const hldb::Program *const program = getProgram();
    return (program == nullptr) ? nullptr
                                : hldb::findByName<hldb::PropertyDecl>("p_req_gnt", program->getPropertyDecls());
  }
};

TEST_F(ProgramConcurrentAssertionTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramConcurrentAssertionTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramConcurrentAssertionTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test (input logic clk, input logic req, input logic gnt);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramConcurrentAssertionTest, PropertyIsClockedOnPosedgeClk) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::PropertyDecl *const decl = getPropertyDecl();
  ASSERT_NE(decl, nullptr) << "property 'p_req_gnt' not found";
  const hldb::PropertySpec *const spec = decl->getPropertySpec();
  ASSERT_NE(spec, nullptr);
  const hldb::Operation *const edge = spec->getClockingEvent<hldb::Operation>();
  ASSERT_NE(edge, nullptr) << "clocking event not found";
  EXPECT_EQ(edge->getOpType(), vpiPosedgeOp);
  ASSERT_NE(edge->getOperands(), nullptr);
  ASSERT_EQ(edge->getOperands()->size(), 1u);
  EXPECT_NE(hldb::getActual<hldb::Net>(edge->getOperands()->at(0)), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(edge->getOperands()->at(0)),
            hldb::findByName<hldb::Net>("clk", program->getNets()));
}

TEST_F(ProgramConcurrentAssertionTest, PropertyBodyIsReqImpliesGntOneCycleLater) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::PropertyDecl *const decl = getPropertyDecl();
  ASSERT_NE(decl, nullptr) << "property 'p_req_gnt' not found";
  ASSERT_NE(decl->getPropertySpec(), nullptr);

  // req |-> ##1 gnt
  const hldb::Operation *const imply = decl->getPropertySpec()->getPropertyExpr<hldb::Operation>();
  ASSERT_NE(imply, nullptr);
  EXPECT_EQ(imply->getOpType(), vpiOverlapImplyOp);
  ASSERT_NE(imply->getOperands(), nullptr);
  ASSERT_EQ(imply->getOperands()->size(), 2u);
  EXPECT_NE(hldb::getActual<hldb::Net>(imply->getOperands()->at(0)), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(imply->getOperands()->at(0)),
            hldb::findByName<hldb::Net>("req", program->getNets()));

  const hldb::Operation *const delay = any_cast<hldb::Operation>(imply->getOperands()->at(1));
  ASSERT_NE(delay, nullptr) << "the consequent shall be a cycle delay";
  EXPECT_EQ(delay->getOpType(), vpiUnaryCycleDelayOp);
  ASSERT_NE(delay->getOperands(), nullptr);
  ASSERT_EQ(delay->getOperands()->size(), 2u);
  const hldb::Net *const gnt = hldb::findByName<hldb::Net>("gnt", program->getNets());
  // The operands of a unary cycle delay are the sequence, then the range (IEEE 1800-2023 Sec 37.54, detail 3).
  EXPECT_NE(hldb::getActual<hldb::Net>(delay->getOperands()->at(0)), nullptr) << "the delayed sequence shall be gnt";
  EXPECT_EQ(hldb::getActual<hldb::Net>(delay->getOperands()->at(0)),
            hldb::findByName<hldb::Net>("gnt", program->getNets()))
      << "the delayed sequence shall be gnt";
  const hldb::Constant *const cycles = any_cast<hldb::Constant>(delay->getOperands()->at(1));
  ASSERT_NE(cycles, nullptr) << "the delay shall be a constant number of cycles";
  EXPECT_EQ(cycles->getDecompile(), std::string_view("1"));
}

TEST_F(ProgramConcurrentAssertionTest, AssertionInstantiatesTheProperty) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Assert *assertion = nullptr;
  if (program->getConcurrentAssertions() != nullptr) {
    for (const hldb::ConcurrentAssertions *const item : *program->getConcurrentAssertions()) {
      if ((item->getAnyType() == hldb::AnyType::Assert) && (item->getName() == "a_req_gnt")) {
        assertion = static_cast<const hldb::Assert *>(item);
      }
    }
  }
  ASSERT_NE(assertion, nullptr) << "assert property labeled 'a_req_gnt' not found";
  const hldb::PropertySpec *const spec = assertion->getProperty<hldb::PropertySpec>();
  ASSERT_NE(spec, nullptr);
  const hldb::PropertyInst *const inst = spec->getPropertyExpr<hldb::PropertyInst>();
  ASSERT_NE(inst, nullptr) << "assert property (p_req_gnt) shall instantiate the named property";
  EXPECT_EQ(inst->getPropertyDecl(), getPropertyDecl());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
