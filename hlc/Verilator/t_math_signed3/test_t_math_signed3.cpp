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
// Arguments: t_math_signed3.hlc
// Source: tests/Verilator/t_math_signed3.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TMathSigned3Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_math_signed3.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TMathSigned3Test, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: `define checkh(gotv,expv) do if ((gotv) "
                  "!== (expv)) begin $write(\"%%Error: %s:%0d: got='h%x exp='h%x\\n\", `__FILE__,`__LINE__, (gotv), "
                  "(expv)); $stop; end while(0)";
  // line 6: `define checkh(gotv,expv) do if ((gotv) !== (expv)) begin $write("%%Error: %s:%0d: got='h%x exp='h%x\n",
  // `__FILE__,`__LINE__, (gotv), (expv)); $stop; end while(0)
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("bug733_ys"), 6, 148), nullptr)
      << "bug733_ys at line 6";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("bug733_zs"), 6, 148), nullptr)
      << "bug733_zs at line 6";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("bug733_qs"), 6, 148), nullptr)
      << "bug733_qs at line 6";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("bug349_s"), 6, 153), nullptr)
      << "bug349_s at line 6";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("bug349_u"), 6, 153), nullptr)
      << "bug349_u at line 6";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("bug349_s"), 6, 145), nullptr)
      << "bug349_s at line 6";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
