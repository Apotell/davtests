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
// Arguments: ClassFuncProto.hlc
// Source: tests/ClassFuncProto/top.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassFuncProtoTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ClassFuncProto.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassFuncProtoTest, ReportsUnsupportedTypespec) {
  // line 50: DD d;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("DD"), 50, 2), nullptr) << "DD at line 50";
  // line 31: REQ t;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("REQ"), 31, 5), nullptr) << "REQ at line 31";
  // line 30: function REQ get_current_item();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("REQ"), 30, 10), nullptr) << "REQ at line 30";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
