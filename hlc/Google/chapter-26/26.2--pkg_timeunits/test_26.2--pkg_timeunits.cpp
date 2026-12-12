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

// IEEE 1800-2023 Sec 26.2 (Syntax 26-1): a package may start with a timeunits_declaration; footnote 3
// allows a later timeunits_declaration as a package_item when it repeats and matches a previous one
// in the same time scope. Package p declares "timeunit 1ns; timeprecision 1ps;" (lines 24-25) and
// repeats "timeunit 1ns;" on line 27, which is legal. Time units are powers of ten in seconds
// (Sec 3.14.2): 1ns is -9 and 1ps is -12.
// Source: tests/Google/chapter-26/26.2--pkg_timeunits.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgTimeunitsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_timeunits.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(PkgTimeunitsTest, TimeUnitAndPrecision) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr) << "package p not found";
  EXPECT_EQ(pkg->getTimeUnit(), -9) << "timeunit 1ns";
  EXPECT_EQ(pkg->getTimePrecision(), -12) << "timeprecision 1ps";
}

TEST_F(PkgTimeunitsTest, NoErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
