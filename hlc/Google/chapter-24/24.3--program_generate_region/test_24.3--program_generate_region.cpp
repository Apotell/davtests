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

// A generate region in a program (IEEE 1800-2023 Sec 24.3, Sec 27.3):
//
//   program test;
//     int count;
//     generate
//       if (1) begin : g_one
//         initial count = 1;
//       end
//     endgenerate
//   endprogram
//
// The source is legal: it shall compile without errors. A generate region is a program_generate_item; it
// holds a conditional generate construct whose named block assigns the program variable count.
//
// Source: tests/Google/chapter-24/24.3--program_generate_region.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/gen_region.h>
#include <hldb/initial.h>
#include <hldb/process_stmt.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramGenerateRegionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_generate_region.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  static const hldb::GenRegion *getRegion() {
    const hldb::Program *const program = getProgram();
    if ((program == nullptr) || (program->getGenStmts() == nullptr)) return nullptr;
    for (const hldb::Any *const item : *program->getGenStmts()) {
      if (item->getAnyType() == hldb::AnyType::GenRegion) return static_cast<const hldb::GenRegion *>(item);
    }
    return nullptr;
  }
};

TEST_F(ProgramGenerateRegionTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramGenerateRegionTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramGenerateRegionTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramGenerateRegionTest, RegionHoldsTheConditionalConstruct) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::GenRegion *const region = getRegion();
  ASSERT_NE(region, nullptr) << "generate region not found";
  ASSERT_NE(region->getStmts(), nullptr);
  ASSERT_EQ(region->getStmts()->size(), 1u);
  const hldb::GenIf *const genIf = any_cast<hldb::GenIf>(region->getStmts()->at(0));
  ASSERT_NE(genIf, nullptr) << "the region shall hold the if generate construct";
  const hldb::Constant *const cond = genIf->getCondition<hldb::Constant>();
  ASSERT_NE(cond, nullptr);
  EXPECT_EQ(cond->getDecompile(), std::string_view("1"));

  const hldb::GenBlock *const block = genIf->getStmt<hldb::GenBlock>();
  ASSERT_NE(block, nullptr);
  EXPECT_EQ(block->getName(), std::string_view("g_one"));
  ASSERT_NE(block->getProcesses(), nullptr);
  const hldb::Initial *initial = nullptr;
  for (const hldb::Process *const item : *block->getProcesses()) {
    if (item->getAnyType() == hldb::AnyType::Initial) initial = static_cast<const hldb::Initial *>(item);
  }
  ASSERT_NE(initial, nullptr) << "initial procedure not found in g_one";
  const hldb::Assignment *const assign = initial->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr)
      << "count in the generate block shall refer to the program variable";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("count", program->getVariables()))
      << "count in the generate block shall refer to the program variable";
  const hldb::Constant *const one = assign->getRhs<hldb::Constant>();
  ASSERT_NE(one, nullptr);
  EXPECT_EQ(one->getDecompile(), std::string_view("1"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
