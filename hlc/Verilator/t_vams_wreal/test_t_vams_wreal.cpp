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
// Arguments: t_vams_wreal.hlc
// Source: tests/Verilator/t_vams_wreal.v
//
// PaUnsupportedKeywordList: it shall be an error if an implementation does not recognize the version
// specifier of `begin_keywords (Sec 22.14).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TVamsWrealTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_vams_wreal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TVamsWrealTest, ReportsPaUnsupportedKeywordList) {
  // line 6: `begin_keywords "VAMS-2.3"
  EXPECT_NE(findEvent(EventType::PaUnsupportedKeywordList, std::string_view("VAMS-2.3"), 6, 1), nullptr)
      << "VAMS-2.3 at line 6";
}

TEST_F(TVamsWrealTest, ReportsUnsupportedTypespec) {
  // line 16: wreal aout;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 16, 4), nullptr) << "wreal at line 16";
  // line 21: wreal vpass;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 21, 4), nullptr) << "wreal at line 21";
  // line 37: wreal vout_split_0;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 37, 5), nullptr) << "wreal at line 37";
  // line 38: wreal vout_split_1;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 38, 5), nullptr) << "wreal at line 38";
  // line 95: output wreal vpass);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 95, 11), nullptr)
      << "wreal at line 95";
  // line 94: (input wreal vin,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 94, 10), nullptr)
      << "wreal at line 94";
  // line 107: wreal in_int = vpass - gnd;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 107, 4), nullptr)
      << "wreal at line 107";
  // line 100: (input wreal vpass,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 100, 10), nullptr)
      << "wreal at line 100";
  // line 101: input wreal gnd,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 101, 10), nullptr)
      << "wreal at line 101";
  // line 114: output wreal vout_split_0,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 114, 11), nullptr)
      << "wreal at line 114";
  // line 115: output wreal vout_split_1);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 115, 11), nullptr)
      << "wreal at line 115";
  // line 134: wreal out;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("wreal"), 134, 4), nullptr)
      << "wreal at line 134";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
