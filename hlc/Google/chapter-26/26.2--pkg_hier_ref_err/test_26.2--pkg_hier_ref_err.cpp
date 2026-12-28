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

// IEEE 1800-2023 Sec 26.2: "Items within packages shall not have hierarchical references to
// identifiers except those created within the package or made visible by import of another
// package." Line 30, "return top.s;", is a hierarchical reference from package p into module top.
// Lines 40-41 call a function and a task of module top2 through its name (top2.hf(), top2.ht()),
// hierarchical references as well (Sec 23.8).
// Source: tests/Google/chapter-26/26.2--pkg_hier_ref_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PkgHierRefErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_hier_ref_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PkgHierRefErrTest, ReportsErrorOnLine30) {
  EXPECT_NE(findEvent(EventType::IllegalHierReference, "top.s", 30, 12), nullptr)
      << "26.2: a package shall not hold a hierarchical reference into a module";
}

TEST_F(PkgHierRefErrTest, ReportsHierarchicalCalls) {
  EXPECT_NE(findEvent(EventType::IllegalHierReference, "top2.hf", 40, 28), nullptr)
      << "26.2: a package shall not call a function of a module through the module's name";
  EXPECT_NE(findEvent(EventType::IllegalHierReference, "top2.ht", 41, 13), nullptr)
      << "26.2: a package shall not call a task of a module through the module's name";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
