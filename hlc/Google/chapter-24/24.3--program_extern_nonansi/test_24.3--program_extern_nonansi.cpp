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

// An extern program declaration with a non-ANSI header followed by the full definition (IEEE 1800-2023
// Sec 24.3, Sec 23.2.1):
//
//   extern program test (a, b);
//
//   program test (a, b);
//     input logic a;
//     output logic b;
//     initial b = a;
//   endprogram
//
// The source is legal: it shall compile without errors. The definition repeats the port list of the
// extern declaration and declares the directions in its body (Sec 23.2.2.1). An input declared with a
// data type but no net type is a net, an output declared with logic is a variable (Sec 23.2.2.3).
//
// Source: tests/Google/chapter-24/24.3--program_extern_nonansi.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramExternNonansiTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_extern_nonansi.hlc"}); }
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

TEST_F(ProgramExternNonansiTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramExternNonansiTest, ExternDeclarationListsAAndB) {
  const hldb::Program *const decl = getProgram(true);
  ASSERT_NE(decl, nullptr) << "extern program 'test' not found";
  ASSERT_NE(decl->getPorts(), nullptr);
  ASSERT_EQ(decl->getPorts()->size(), 2u);
  EXPECT_EQ(decl->getPorts()->at(0)->getName(), std::string_view("a"));
  EXPECT_EQ(decl->getPorts()->at(1)->getName(), std::string_view("b"));
}

TEST_F(ProgramExternNonansiTest, DefinitionPorts) {
  const hldb::Program *const def = getProgram(false);
  ASSERT_NE(def, nullptr) << "definition of program 'test' not found";
  ASSERT_NE(def->getPorts(), nullptr);
  ASSERT_EQ(def->getPorts()->size(), 2u);
  const hldb::Net *const a = hldb::findByName<hldb::Net>("a", def->getNets());
  const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", def->getVariables());
  ASSERT_NE(a, nullptr) << "input logic a shall be a net";
  ASSERT_NE(b, nullptr) << "output logic b shall be a variable";
  EXPECT_EQ(a->getNetType(), vpiWire);

  const hldb::Port *const pa = def->getPorts()->at(0);
  const hldb::Port *const pb = def->getPorts()->at(1);
  EXPECT_EQ(pa->getName(), std::string_view("a"));
  EXPECT_EQ(pa->getDirection(), vpiInput);
  EXPECT_EQ(hldb::getActual<hldb::Net>(pa->getLowConn()), a);
  EXPECT_EQ(pb->getName(), std::string_view("b"));
  EXPECT_EQ(pb->getDirection(), vpiOutput);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(pb->getLowConn()), b);
}

TEST_F(ProgramExternNonansiTest, InitialAssignsAToB) {
  const hldb::Program *const def = getProgram(false);
  ASSERT_NE(def, nullptr) << "definition of program 'test' not found";
  ASSERT_NE(def->getProcesses(), nullptr);
  ASSERT_EQ(def->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(def->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr) << "initial procedure not found";
  const hldb::Assignment *const assign = initial->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  EXPECT_TRUE(assign->getBlocking());
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("b", def->getVariables()));
  EXPECT_NE(hldb::getActual<hldb::Net>(assign->getRhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(assign->getRhs()), hldb::findByName<hldb::Net>("a", def->getNets()));
}

TEST_F(ProgramExternNonansiTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 25: program test (a, b);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 25, 9), nullptr)
      << "test at line 25";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
