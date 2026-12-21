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

// IEEE 1800-2023 Sec 26.2: "Packages may contain processes inside checkers only. Therefore, net
// declarations with implicit continuous assignments are not allowed." Line 25, "wire w = 1'b1;",
// is such a net declaration inside package p.
// Source: tests/Google/chapter-26/26.2--pkg_net_cont_assign_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PkgNetContAssignErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_net_cont_assign_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PkgNetContAssignErrTest, ReportsErrorOnNetDeclAssignment) {
  EXPECT_NE(findEvent(EventType::CompPackageNetDeclAssign, "w", 25, 8), nullptr)
      << "26.2: a package shall not contain a net declaration assignment";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
