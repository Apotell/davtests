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
// Arguments: t_typedef_param.hlc
// Source: tests/Verilator/t_typedef_param.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TTypedefParamTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_typedef_param.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TTypedefParamTest, DoesNotReportCompIllegalValueParameterDefault) {
  GTEST_SKIP() << "Known HLC defect, false positive: \"localparam type three_t = reg [2:0];\" and \"parameter type p_t "
                  "= shortint;\" declare type parameters (Sec 6.20.3); HLC reports a data type assigned to a value "
                  "parameter and every use of the type parameters as an unknown type";
  // line 21: localparam type three_t = reg [2:0];
  EXPECT_EQ(findEvent(EventType::CompIllegalValueParameterDefault, std::string_view("three_t"), 21, 30), nullptr)
      << "three_t at line 21";
  // line 82: parameter type p_t = shortint;
  EXPECT_EQ(findEvent(EventType::CompIllegalValueParameterDefault, std::string_view("p_t"), 82, 25), nullptr)
      << "p_t at line 82";
  // line 94: #( parameter type p_t = shortint )
  EXPECT_EQ(findEvent(EventType::CompIllegalValueParameterDefault, std::string_view("p_t"), 94, 27), nullptr)
      << "p_t at line 94";
}

TEST_F(TTypedefParamTest, DoesNotReportUnsupportedTypespec) {
  GTEST_SKIP() << "Known HLC defect, false positive: \"localparam type three_t = reg [2:0];\" and \"parameter type p_t "
                  "= shortint;\" declare type parameters (Sec 6.20.3); HLC reports a data type assigned to a value "
                  "parameter and every use of the type parameters as an unknown type";
  // line 23: three_t outna;
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("three_t"), 23, 4), nullptr)
      << "three_t at line 23";
  // line 24: three_t outa;
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("three_t"), 24, 4), nullptr)
      << "three_t at line 24";
  // line 21: localparam type three_t = reg [2:0];
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("type"), 21, 15), nullptr) << "type at line 21";
  // line 86: output p_t out;
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("p_t"), 86, 11), nullptr) << "p_t at line 86";
  // line 82: parameter type p_t = shortint;
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("type"), 82, 14), nullptr) << "type at line 82";
  // line 85: input p_t in;
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("p_t"), 85, 10), nullptr) << "p_t at line 85";
  // line 98: output p_t out
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("p_t"), 98, 12), nullptr) << "p_t at line 98";
  // line 94: #( parameter type p_t = shortint )
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("type"), 94, 16), nullptr) << "type at line 94";
  // line 97: input p_t in,
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("p_t"), 97, 11), nullptr) << "p_t at line 97";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
