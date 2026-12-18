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
// Arguments: t_vams_basic.hlc
// Source: tests/Verilator/t_vams_basic.v
//
// PaUnsupportedKeywordList: it shall be an error if an implementation does not recognize the version
// specifier of `begin_keywords (Sec 22.14).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TVamsBasicTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_vams_basic.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TVamsBasicTest, ReportsPaUnsupportedKeywordList) {
  // line 6: `begin_keywords "VAMS-2.3"
  EXPECT_NE(findEvent(EventType::PaUnsupportedKeywordList, std::string_view("VAMS-2.3"), 6, 1), nullptr)
      << "VAMS-2.3 at line 6";
}

TEST_F(TVamsBasicTest, ReportsUnsupportedTypespec) {
  // line 23: wreal wr;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 23, 4), nullptr) << "wreal at line 23";
  // line 42: input wreal wr
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 42, 12), nullptr)
      << "wreal at line 42";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
