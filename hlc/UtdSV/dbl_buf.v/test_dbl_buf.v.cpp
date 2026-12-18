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
// Arguments: dbl_buf.v.hlc
// Source: tests/UtdSV/dbl_buf.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class DblBufVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "dbl_buf.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(DblBufVTest, ReportsUnsupportedTypespec) {
  // line 95: dffrle_ns buf1_older_ff (.din(~buf1_older),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 95, 4), nullptr)
      << "dffrle_ns at line 95";
  // line 106: dffrle_ns buf0_vld_ff (.din(wr_buf0),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 106, 4), nullptr)
      << "dffrle_ns at line 106";
  // line 112: dffrle_ns buf1_vld_ff (.din(wr_buf1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 112, 4), nullptr)
      << "dffrle_ns at line 112";
  // line 118: dffe_ns #(BUF_WIDTH) buf0_obj_ff (.din(din),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 118, 4), nullptr)
      << "dffe_ns at line 118";
  // line 123: dffe_ns #(BUF_WIDTH) buf1_obj_ff (.din(din),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 123, 4), nullptr)
      << "dffe_ns at line 123";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
