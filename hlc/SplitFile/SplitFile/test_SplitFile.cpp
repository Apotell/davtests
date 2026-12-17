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
// Arguments: SplitFile.hlc
// Source: tests/SplitFile/top1.v
// Source: tests/SplitFile/top.v
// Source: tests/SplitFile/top2.v
//
// CompMultiplyDefinedDesignUnit: module names share the definitions name space (Sec 3.13), so a second
// module with the same name collides with the first.
// CompTooManyPortConnections: the instance gives more ordered port connections than the module has
// ports (Sec 23.3.2.1).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompImplicitPortConnectionUndeclared: .* is equivalent to an implicit .name connection for every port
// (Sec 23.3.2.4); only a port with a default value may be left out. These ports have no default, and it
// shall be an error if the name has not been declared before the connection (Sec 23.3.2.3).
// CompMultiplyDefinedClass: the same class name is declared twice in one package; within a name space
// it shall be illegal to redeclare a name (Sec 3.13).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SplitFileTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SplitFile.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SplitFileTest, ReportsCompMultiplyDefinedDesignUnit) {
  // top1.v:21: module bottom1 () ;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("bottom1"), 21, 1), nullptr)
      << "bottom1 at top1.v:21";
  // top1.v:26: module bottom2 () ;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("bottom2"), 26, 1), nullptr)
      << "bottom2 at top1.v:26";
  // top1.v:46: module bottom3 () ;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("bottom3"), 46, 1), nullptr)
      << "bottom3 at top1.v:46";
}

TEST_F(SplitFileTest, ReportsCompTooManyPortConnections) {
  // top.v:12: bottom3 u2 (a[0], b);
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("u2"), 12, 20), nullptr)
      << "u2 at top.v:12";
}

TEST_F(SplitFileTest, ReportsUnsupportedTypespec) {
  // top.v:28: ddr \g_datapath:0:g_io
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ddr"), 28, 2), nullptr) << "ddr at top.v:28";
  // top.v:91: ddr \g_datapath:0:g_io
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ddr"), 91, 2), nullptr) << "ddr at top.v:91";
}

TEST_F(SplitFileTest, ReportsCompImplicitPortConnectionUndeclared) {
  // top.v:14: my_interface my_interface(.*);
  EXPECT_NE(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("clock"), 14, 28), nullptr)
      << "clock at top.v:14";
  EXPECT_NE(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("select"), 14, 28), nullptr)
      << "select at top.v:14";
  EXPECT_NE(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("data"), 14, 28), nullptr)
      << "data at top.v:14";
}

TEST_F(SplitFileTest, ReportsCompMultiplyDefinedClass) {
  // top2.v:135: class blah31;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedClass, std::string_view("blah31"), 135, 1), nullptr)
      << "blah31 at top2.v:135";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
