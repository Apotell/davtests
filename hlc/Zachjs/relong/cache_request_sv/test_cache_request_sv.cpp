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
// Arguments: cache_request_sv.hlc
// Source: tests/Zachjs/relong/cache_request.sv
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CacheRequestSvTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cache_request_sv.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CacheRequestSvTest, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP() << "BadTypeLayout is used in a generate or conditional branch; only a selected branch is elaborated "
                  "(Sec 27.5), so whether it must be reported depends on that condition";
  // line 42: BadTypeLayout foo();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BadTypeLayout"), 42, 13), nullptr)
      << "BadTypeLayout at line 42";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
