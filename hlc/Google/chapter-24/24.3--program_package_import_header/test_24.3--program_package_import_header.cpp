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

// A program header with a package import used by the port list (IEEE 1800-2023 Sec 24.3, Sec 26.4):
//
//   package pkg;
//     typedef logic [3:0] nibble_t;
//   endpackage
//
//   program test import pkg::*; (input nibble_t n);
//     initial $display("n=%0d", n);
//   endprogram
//
// The source is legal: it shall compile without errors. The import in the header makes nibble_t visible
// in the port list (Sec 26.4). The input n has a data type and no net type, so it is a net (Sec 23.2.2.3)
// of type pkg::nibble_t.
//
// Source: tests/Google/chapter-24/24.3--program_package_import_header.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/net.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/port.h>
#include <hldb/program.h>
#include <hldb/ref_typespec.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramPackageImportHeaderTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_package_import_header.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  static const hldb::Package *getPackage() {
    return hldb::findByDefName<hldb::Package>("pkg", m_design->getAllPackages());
  }
};

TEST_F(ProgramPackageImportHeaderTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramPackageImportHeaderTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramPackageImportHeaderTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 27: program test import pkg::*; (input nibble_t n);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 27, 9), nullptr)
      << "test at line 27";
}

TEST_F(ProgramPackageImportHeaderTest, ProgramImportsPkg) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getPackageImports(), nullptr);
  ASSERT_EQ(program->getPackageImports()->size(), 1u);
  EXPECT_EQ(program->getPackageImports()->at(0)->getName(), std::string_view("pkg"));
}

TEST_F(ProgramPackageImportHeaderTest, PortNHasTheImportedType) {
  const hldb::Package *const pkg = getPackage();
  ASSERT_NE(pkg, nullptr) << "package 'pkg' not found";
  const hldb::Typedef *const nibble = hldb::findByName<hldb::Typedef>("nibble_t", pkg->getTypedefs());
  ASSERT_NE(nibble, nullptr) << "typedef 'nibble_t' not found";
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getPorts(), nullptr);
  ASSERT_EQ(program->getPorts()->size(), 1u);
  const hldb::Port *const port = program->getPorts()->at(0);
  EXPECT_EQ(port->getName(), std::string_view("n"));
  EXPECT_EQ(port->getDirection(), vpiInput);
  const hldb::Net *const n = hldb::findByName<hldb::Net>("n", program->getNets());
  ASSERT_NE(n, nullptr) << "input n shall be a net";
  EXPECT_EQ(hldb::getActual<hldb::Net>(port->getLowConn()), n);
  ASSERT_NE(n->getTypespec(), nullptr);
  const hldb::TypedefTypespec *const ts = n->getTypespec()->getActual<hldb::TypedefTypespec>();
  ASSERT_NE(ts, nullptr) << "the type of n shall be the typedef nibble_t";
  EXPECT_EQ(ts->getTypedef(), nibble);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
