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
// Arguments: sv_bus_mux_demux_mux.hlc
// Source: tests/Verilator/t_sv_bus_mux_demux/sv_bus_mux_demux_mux.sv
//
// CompUndefinedPackage: a package import shall name a declared package (Sec 26.3).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SvBusMuxDemuxMuxTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sv_bus_mux_demux_mux.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SvBusMuxDemuxMuxTest, ReportsCompUndefinedPackage) {
  // line 8: import package_bus::*;
  EXPECT_NE(findEvent(EventType::CompUndefinedPackage, std::string_view("package_bus"), 8, 8), nullptr)
      << "package_bus at line 8";
  // line 9: import package_str::*;
  EXPECT_NE(findEvent(EventType::CompUndefinedPackage, std::string_view("package_str"), 9, 8), nullptr)
      << "package_str at line 9";
  // line 10: import package_uni::*;
  EXPECT_NE(findEvent(EventType::CompUndefinedPackage, std::string_view("package_uni"), 10, 8), nullptr)
      << "package_uni at line 10";
}

TEST_F(SvBusMuxDemuxMuxTest, ReportsUnsupportedTypespec) {
  // line 35: t_uni pkt_uni; // transfer packet as an union
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_uni"), 35, 1), nullptr) << "t_uni at line 35";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
