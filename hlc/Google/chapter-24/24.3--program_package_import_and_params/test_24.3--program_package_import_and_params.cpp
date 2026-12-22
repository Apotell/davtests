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

// A program header with a package import followed by a parameter port list (IEEE 1800-2023 Sec 24.3,
// Sec 26.4):
//
//   package pkg;
//     localparam int DEPTH = 8;
//   endpackage
//
//   program test import pkg::*; #(parameter int D = DEPTH);
//     initial $display("D=%0d", D);
//   endprogram
//
// The source is legal: it shall compile without errors. The import in the header makes DEPTH visible in
// the parameter port list (Sec 26.4), so the default of D is the parameter DEPTH of pkg.
//
// Source: tests/Google/chapter-24/24.3--program_package_import_and_params.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/named_argument.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/parameter.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramPackageImportAndParamsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_package_import_and_params.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  static const hldb::Package *getPackage() {
    return hldb::findByDefName<hldb::Package>("pkg", m_design->getAllPackages());
  }

  // The initial procedures of the program, in source order.
  template <typename T> static std::vector<const hldb::Initial *> getInitials(const T *scope) {
    std::vector<const hldb::Initial *> initials;
    if ((scope == nullptr) || (scope->getProcesses() == nullptr)) return initials;
    for (const hldb::Process *const process : *scope->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial)
        initials.emplace_back(static_cast<const hldb::Initial *>(process));
    }
    return initials;
  }
};

TEST_F(ProgramPackageImportAndParamsTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramPackageImportAndParamsTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramPackageImportAndParamsTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 27: program test import pkg::*; #(parameter int D = DEPTH);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 27, 9), nullptr)
      << "test at line 27";
}

TEST_F(ProgramPackageImportAndParamsTest, ProgramImportsPkg) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getPackageImports(), nullptr);
  ASSERT_EQ(program->getPackageImports()->size(), 1u);
  EXPECT_EQ(program->getPackageImports()->at(0)->getName(), std::string_view("pkg"));
}

TEST_F(ProgramPackageImportAndParamsTest, DefaultOfDIsDepthOfPkg) {
  const hldb::Package *const pkg = getPackage();
  ASSERT_NE(pkg, nullptr) << "package 'pkg' not found";
  const hldb::Parameter *const depth = hldb::findByName<hldb::Parameter>("DEPTH", pkg->getParameters());
  ASSERT_NE(depth, nullptr) << "parameter 'DEPTH' not found";
  EXPECT_TRUE(depth->getLocalParam());
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Parameter *const D = hldb::findByName<hldb::Parameter>("D", program->getParameters());
  ASSERT_NE(D, nullptr) << "parameter 'D' not found";
  EXPECT_FALSE(D->getLocalParam()) << "D is declared in the parameter port list";
  EXPECT_EQ(hldb::getActual<hldb::Parameter>(D->getExpr()), depth) << "the default of D shall be pkg::DEPTH";
}

TEST_F(ProgramPackageImportAndParamsTest, InitialDisplaysD) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(program);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::SysTaskCall *const display = initials[0]->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(display, nullptr) << "initial shall call $display";
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 2u);
  EXPECT_NE(hldb::getActual<hldb::Parameter>(display->getArguments()->at(1)->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Parameter>(display->getArguments()->at(1)->getHighConn()),
            hldb::findByName<hldb::Parameter>("D", program->getParameters()));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
