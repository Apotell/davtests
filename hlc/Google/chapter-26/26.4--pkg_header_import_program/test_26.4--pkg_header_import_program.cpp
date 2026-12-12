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

// IEEE 1800-2023 Sec 26.4: "Package items that are imported as part of a module, interface, or
// program header are visible throughout the module, interface, or program, including in parameter
// and port declarations." Program prg imports p::byte_t in its header (line 27); port d (line 27)
// and the variable q (line 28) are of type p::byte_t.
// Source: tests/Google/chapter-26/26.4--pkg_header_import_program.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/port.h>
#include <hldb/program.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgHeaderImportProgramTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.4--pkg_header_import_program.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The import of 'item' from package 'name' in 'imports', or nullptr.
  static const hldb::PackageImport *findImport(const hldb::PackageImportCollection *imports, std::string_view name,
                                               std::string_view item) {
    if (imports == nullptr) return nullptr;
    for (const hldb::PackageImport *const imp : *imports) {
      if ((imp->getName() == name) && (imp->getItem() == item)) return imp;
    }
    return nullptr;
  }

  // Verifies that the type of 'object' is the typedef 'type' declared in package 'pkg'.
  static void ExpectTypedef(const hldb::Any *object, std::string_view pkg, std::string_view type,
                            std::string_view what) {
    ASSERT_NE(object, nullptr) << what << " not found";
    const hldb::Package *const p = getPkg(pkg);
    ASSERT_NE(p, nullptr) << "package " << pkg << " not found";
    const hldb::Typedef *const expected = hldb::findByName<hldb::Typedef>(type, p->getTypedefs());
    ASSERT_NE(expected, nullptr) << "typedef " << type << " not found in " << pkg;
    const hldb::TypedefTypespec *const tts = hldb::getTypespec<hldb::TypedefTypespec>(object);
    ASSERT_NE(tts, nullptr) << "26.4: the type of " << what << " resolves to a typedef";
    EXPECT_EQ(tts->getTypedef(), expected) << "26.4: " << what << " is of type " << pkg << "::" << type;
  }
};

TEST_F(PkgHeaderImportProgramTest, HeaderImportIsRecorded) {
  const hldb::Program *const scope = hldb::findByDefName<hldb::Program>("prg", m_design->getAllPrograms());
  ASSERT_NE(scope, nullptr) << "program prg not found";
  ASSERT_NE(scope->getPackageImports(), nullptr) << "26.4: the header imports are recorded on program prg";
  EXPECT_EQ(scope->getPackageImports()->size(), 1u);
  EXPECT_NE(findImport(scope->getPackageImports(), "p", "byte_t"), nullptr) << "26.4: p::byte_t";
}

TEST_F(PkgHeaderImportProgramTest, PortTypeIsPackageType) {
  const hldb::Program *const scope = hldb::findByDefName<hldb::Program>("prg", m_design->getAllPrograms());
  ASSERT_NE(scope, nullptr);
  ExpectTypedef(hldb::findByName<hldb::Port>("d", scope->getPorts()), "p", "byte_t", "port d");
}

TEST_F(PkgHeaderImportProgramTest, ItemTypeIsPackageType) {
  const hldb::Program *const scope = hldb::findByDefName<hldb::Program>("prg", m_design->getAllPrograms());
  ASSERT_NE(scope, nullptr);
  ExpectTypedef(hldb::findByName<hldb::Variable>("q", scope->getVariables()), "p", "byte_t", "variable q");
}

TEST_F(PkgHeaderImportProgramTest, NoErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// HLC warns on every program block that programs are discouraged in favor of UVM; the warning
// names the program at its declaration.
TEST_F(PkgHeaderImportProgramTest, ProgramUsageWarning) {
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, "prg", 27, 9), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
