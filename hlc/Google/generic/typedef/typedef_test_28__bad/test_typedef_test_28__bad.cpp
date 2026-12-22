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

// A forward typedef that is never completed (IEEE 1800-2023 Sec 6.18):
//
//   typedef missing_forward_typedef;          // line 23
//   module test;
//   endmodule
//
// The type of a forward typedef shall be defined in the same local scope; it is an error if the type
// identifier does not resolve to a data type (Sec 6.18). The source shall be rejected:
// - UnsupportedTypespec: a type name shall resolve to a declared type (Sec 6.18, Sec 26.3).
//
// Source: tests/Google/generic/typedef/typedef_test_28__bad.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/unit.h>

#include <gtest/gtest.h>

namespace hlc {

class TypedefTest28BadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "typedef_test_28__bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TypedefTest28BadTest, ReportsUnsupportedTypespec) {
  // line 23: typedef missing_forward_typedef;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("missing_forward_typedef"), 23, 1), nullptr)
      << "missing_forward_typedef at line 23";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
