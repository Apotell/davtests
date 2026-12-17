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
// Arguments: TimeUnit.hlc
// Source: tests/TimeUnit/top1.v
// Source: tests/TimeUnit/top.v
//
// CompMultiplyDefinedDesignUnit: module names share the definitions name space (Sec 3.13), so a second
// module with the same name collides with the first.
// CompTooManyPortConnections: the instance gives more ordered port connections than the module has
// ports (Sec 23.3.2.1).
// CompImplicitPortConnectionUndeclared: .* is equivalent to an implicit .name connection for every port
// (Sec 23.3.2.4); only a port with a default value may be left out. These ports have no default, and it
// shall be an error if the name has not been declared before the connection (Sec 23.3.2.3).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TimeUnitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "TimeUnit.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TimeUnitTest, ReportsCompMultiplyDefinedDesignUnit) {
  // top1.v:122: module splice1();
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("splice1"), 122, 1), nullptr)
      << "splice1 at top1.v:122";
  // top1.v:194: module splice1();
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("splice1"), 194, 1), nullptr)
      << "splice1 at top1.v:194";
  // top1.v:253: module splice1();
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("splice1"), 253, 1), nullptr)
      << "splice1 at top1.v:253";
  // top1.v:272: module bottom1 () ;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("bottom1"), 272, 1), nullptr)
      << "bottom1 at top1.v:272";
  // top1.v:277: module bottom2 () ;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("bottom2"), 277, 1), nullptr)
      << "bottom2 at top1.v:277";
  // top1.v:297: module bottom3 () ;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("bottom3"), 297, 1), nullptr)
      << "bottom3 at top1.v:297";
}

TEST_F(TimeUnitTest, ReportsCompTooManyPortConnections) {
  // top.v:7: bottom3 u2 (a[0], b);
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("u2"), 7, 20), nullptr)
      << "u2 at top.v:7";
}

TEST_F(TimeUnitTest, ReportsCompImplicitPortConnectionUndeclared) {
  // top.v:9: my_interface my_interface(.*);
  EXPECT_NE(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("clock"), 9, 28), nullptr)
      << "clock at top.v:9";
  EXPECT_NE(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("select"), 9, 28), nullptr)
      << "select at top.v:9";
  EXPECT_NE(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("data"), 9, 28), nullptr)
      << "data at top.v:9";
}

TEST_F(TimeUnitTest, ReportsUnsupportedTypespec) {
  // top.v:24: ddr \g_datapath:0:g_io
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ddr"), 24, 2), nullptr) << "ddr at top.v:24";
  // top.v:87: ddr \g_datapath:0:g_io
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ddr"), 87, 2), nullptr) << "ddr at top.v:87";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
