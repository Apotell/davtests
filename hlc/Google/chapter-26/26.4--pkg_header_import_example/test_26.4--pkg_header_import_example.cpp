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
// and port declarations." The example of the standard: module M imports A::instruction_t and B::*
// in its header (line 34); port a (line 37) is of type A::instruction_t and port OK (line 39) of
// type B::boolean_t. Port a has no net or variable keyword, so it defaults to a net (Sec 23.2.2.3), and a
// net of an unpacked structure whose members are bit is not a valid net data type (Sec 6.7.1); that is the
// only error the example gets.
// Source: tests/Google/chapter-26/26.4--pkg_header_import_example.sv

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
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgHeaderImportExampleTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.4--pkg_header_import_example.hlc"}); }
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

TEST_F(PkgHeaderImportExampleTest, HeaderImportsAreRecorded) {
  const hldb::Module *const scope = getModule("M");
  ASSERT_NE(scope, nullptr) << "module M not found";
  ASSERT_NE(scope->getPackageImports(), nullptr) << "26.4: the header imports are recorded on module M";
  EXPECT_EQ(scope->getPackageImports()->size(), 2u);
  EXPECT_NE(findImport(scope->getPackageImports(), "A", "instruction_t"), nullptr) << "26.4: A::instruction_t";
  EXPECT_NE(findImport(scope->getPackageImports(), "B", "*"), nullptr) << "26.4: B::*";
}

TEST_F(PkgHeaderImportExampleTest, PortAIsInstructionT) {
  const hldb::Module *const scope = getModule("M");
  ASSERT_NE(scope, nullptr);
  ExpectTypedef(hldb::findByName<hldb::Port>("a", scope->getPorts()), "A", "instruction_t", "port a");
}

TEST_F(PkgHeaderImportExampleTest, PortOKIsBooleanT) {
  const hldb::Module *const scope = getModule("M");
  ASSERT_NE(scope, nullptr);
  ExpectTypedef(hldb::findByName<hldb::Port>("OK", scope->getPorts()), "B", "boolean_t", "port OK");
}

TEST_F(PkgHeaderImportExampleTest, ImportedTypeOfPortAIsNotAValidNetDataType) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  // Sec 23.2.2.3: "For input and inout ports, the port shall default to a net of default net type." Sec 6.7.1:
  // a net data type is a 4-state integral type or a fixed-size unpacked structure whose members are valid;
  // instruction_t has bit members, a 2-state type.
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, "a", 37, 24), nullptr)
      << "'input instruction_t a' is a net of a structure with 2-state members";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
