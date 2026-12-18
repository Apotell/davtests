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

// Diagnostics HLC reports for the source of this test, each checked against IEEE 1800-2023.
// Arguments: UnitLibrary.hlc
// Source: tests/UnitLibrary/top.v
// Source: tests/UnitLibrary/libwconfig/libw.cfg
//
// CompMultiplyDefinedDesignUnit: module names share the definitions name space (Sec 3.13), so a second
// module with the same name collides with the first.
// CmdUndefinedConfig: a configuration named on the command line is not declared in any of the given
// configuration files (Sec 33.4).
// LibIllegalConfig: the instance name of an instance clause is a hierarchical name starting at the
// top-level module of the config, the cell in its design statement (Sec 33.4.1.3); these names do not
// start at wtop.
//
// top.v and rtl/adder.v are both mapped to library rtlLib (lib.map) and both define module m.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UnitLibraryTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitLibrary.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UnitLibraryTest, ReportsCompMultiplyDefinedDesignUnit) {
  // top.v:9: module m();
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("m"), 9, 1), nullptr)
      << "m at top.v:9";
}

TEST_F(UnitLibraryTest, ReportsCmdUndefinedConfig) {
  EXPECT_NE(findEvent(EventType::CmdUndefinedConfig, std::string_view("bad")), nullptr) << "bad on the command line";
}

TEST_F(UnitLibraryTest, ReportsLibIllegalConfig) {
  // libwconfig/libw.cfg:9: instance sub2 liblist libw2;
  EXPECT_NE(findEvent(EventType::LibIllegalConfig, std::string_view("sub2"), 9, 1), nullptr)
      << "sub2 at libwconfig/libw.cfg:9";
  // libwconfig/libw.cfg:11: instance sub3 liblist libw1;
  EXPECT_NE(findEvent(EventType::LibIllegalConfig, std::string_view("sub3"), 11, 1), nullptr)
      << "sub3 at libwconfig/libw.cfg:11";
  // libwconfig/libw.cfg:13: instance sub4 use libw.libw:config;
  EXPECT_NE(findEvent(EventType::LibIllegalConfig, std::string_view("sub4"), 13, 1), nullptr)
      << "sub4 at libwconfig/libw.cfg:13";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
