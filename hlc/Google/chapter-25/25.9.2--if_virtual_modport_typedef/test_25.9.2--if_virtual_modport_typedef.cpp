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

// IEEE 1800-2023 Sec 25.9.2 ('typedef virtual A_Bus.STB SYNCTB;'): inside program T, SYNCTB (line 32)
// is the virtual interface type A_Bus with modport STB selected; the modport is part of the type.
// Source: tests/Google/chapter-25/25.9.2--if_virtual_modport_typedef.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/modport.h>
#include <hldb/program.h>
#include <hldb/ref_typespec.h>
#include <hldb/typedef.h>

#include <gtest/gtest.h>

namespace hlc {

class IfVirtualModportTypedefTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.9.2--if_virtual_modport_typedef.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// Line 32: 'typedef virtual A_Bus.STB SYNCTB;'
TEST_F(IfVirtualModportTypedefTest, TypedefSelectsModport) {
  const hldb::Interface *const bus = hldb::findByDefName<hldb::Interface>("A_Bus", m_design->getAllInterfaces());
  ASSERT_NE(bus, nullptr);
  const hldb::Modport *const stb = hldb::findByName<hldb::Modport>("STB", bus->getModports());
  ASSERT_NE(stb, nullptr) << "modport STB";
  const hldb::Program *const prog = hldb::findByDefName<hldb::Program>("T", m_design->getAllPrograms());
  ASSERT_NE(prog, nullptr) << "program T";
  const hldb::Typedef *const td = hldb::findByName<hldb::Typedef>("SYNCTB", prog->getTypedefs());
  ASSERT_NE(td, nullptr) << "typedef SYNCTB";
  ASSERT_NE(td->getAlias(), nullptr);
  const hldb::InterfaceTypespec *const its = any_cast<hldb::InterfaceTypespec>(td->getAlias()->getActual());
  ASSERT_NE(its, nullptr) << "SYNCTB should denote an interface type";
  EXPECT_TRUE(its->getVirtual());
  EXPECT_EQ(its->getInterface(), bus);
  EXPECT_EQ(its->getModport(), stb);
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfVirtualModportTypedefTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

// HLC warns on every program block that programs are discouraged in favor of UVM; the warning
// names the program at its declaration.
TEST_F(IfVirtualModportTypedefTest, ProgramUsageWarning) {
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, "T", 31, 9), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
