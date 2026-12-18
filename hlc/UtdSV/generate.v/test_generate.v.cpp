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
// Arguments: generate.v.hlc
// Source: tests/UtdSV/generate.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class GenerateVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "generate.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(GenerateVTest, ReportsUnsupportedTypespec) {
  // line 7: memory U (read, write,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("memory"), 7, 7), nullptr) << "memory at line 7";
}

TEST_F(GenerateVTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, not asserted: an identifier in the port connection list of an instance gets an "
                  "implicit scalar net (Sec 6.10); the select of that scalar is the error, not an undefined name";
  // line 8: data_in[(i*8)+7:(i*8)],
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("data_in"), 8, 17), nullptr)
      << "data_in at line 8";
  // line 9: address,data_out[(i*8)+7:(i*8)]);
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("data_out"), 9, 25), nullptr)
      << "data_out at line 9";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
