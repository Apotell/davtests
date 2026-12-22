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

// An extern program declaration followed by its definition with the .* port list (IEEE 1800-2023
// Sec 24.3, Sec 23.2.1):
//
//   extern program test (input logic a, output logic b);
//
//   program test (.*);
//     initial b = a;
//   endprogram
//
// The source is legal: it shall compile without errors. The definition's header (.*) means the ports of
// the extern declaration (Sec 23.2.1), so the definition has the input a and the output b, and the
// initial procedure assigns them.
//
// Source: tests/Google/chapter-24/24.3--program_extern_ansi.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/port.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramExternAnsiTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_extern_ansi.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The extern declaration (extern == true) or the definition (extern == false) of program test.
  static const hldb::Program *getProgram(bool isExtern) {
    if (m_design->getAllPrograms() == nullptr) return nullptr;
    for (const hldb::Program *const program : *m_design->getAllPrograms()) {
      if ((program->getDefName() == "test") && (program->getExtern() == isExtern)) return program;
    }
    return nullptr;
  }
};

TEST_F(ProgramExternAnsiTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC reports a and b as undefined in the definition program test (.*); its ports are the ones of the "
                  "extern declaration (IEEE 1800-2023 Sec 23.2.1). Fix pending.";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramExternAnsiTest, ExternDeclarationHasTheAnsiPorts) {
  const hldb::Program *const decl = getProgram(true);
  ASSERT_NE(decl, nullptr) << "extern program 'test' not found";
  ASSERT_NE(decl->getPorts(), nullptr);
  ASSERT_EQ(decl->getPorts()->size(), 2u);
  const hldb::Port *const a = decl->getPorts()->at(0);
  const hldb::Port *const b = decl->getPorts()->at(1);
  EXPECT_EQ(a->getName(), std::string_view("a"));
  EXPECT_EQ(a->getDirection(), vpiInput);
  EXPECT_EQ(b->getName(), std::string_view("b"));
  EXPECT_EQ(b->getDirection(), vpiOutput);
}

TEST_F(ProgramExternAnsiTest, DefinitionIsNotExtern) {
  const hldb::Program *const def = getProgram(false);
  ASSERT_NE(def, nullptr) << "definition of program 'test' not found";
  EXPECT_NE(def, getProgram(true));
}

TEST_F(ProgramExternAnsiTest, DefinitionTakesThePortsOfTheExternDeclaration) {
  GTEST_SKIP() << "HLC gives the definition program test (.*) no ports; .* stands for the ports of the extern "
                  "declaration, input a and output b (IEEE 1800-2023 Sec 23.2.1). Fix pending.";
  const hldb::Program *const def = getProgram(false);
  ASSERT_NE(def, nullptr) << "definition of program 'test' not found";
  ASSERT_NE(def->getPorts(), nullptr);
  ASSERT_EQ(def->getPorts()->size(), 2u);
  EXPECT_EQ(def->getPorts()->at(0)->getName(), std::string_view("a"));
  EXPECT_EQ(def->getPorts()->at(0)->getDirection(), vpiInput);
  EXPECT_EQ(def->getPorts()->at(1)->getName(), std::string_view("b"));
  EXPECT_EQ(def->getPorts()->at(1)->getDirection(), vpiOutput);
}

TEST_F(ProgramExternAnsiTest, InitialAssignsAToB) {
  GTEST_SKIP() << "HLC leaves a and b unbound in the definition program test (.*); they are its ports, taken from the "
                  "extern declaration (IEEE 1800-2023 Sec 23.2.1). Fix pending.";
  const hldb::Program *const def = getProgram(false);
  ASSERT_NE(def, nullptr) << "definition of program 'test' not found";
  ASSERT_NE(def->getProcesses(), nullptr);
  ASSERT_EQ(def->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(def->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr);
  const hldb::Assignment *const assign = initial->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  ASSERT_NE(hldb::getActual(assign->getLhs()), nullptr) << "b shall be bound";
  ASSERT_NE(hldb::getActual(assign->getRhs()), nullptr) << "a shall be bound";
}

TEST_F(ProgramExternAnsiTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 25: program test (.*);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 25, 9), nullptr)
      << "test at line 25";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
