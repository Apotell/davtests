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

// An include of a file that cannot be found (IEEE 1800-2023 Sec 22.4):
//
//   `include "ivltests/pr224.v"  // line 2
//
// The test is compiled with -wd tests/Icarus/ivltests +incdir+., so "ivltests/pr224.v" is looked up as
// tests/Icarus/ivltests/ivltests/pr224.v, which does not exist (the source was written for a run from tests/Icarus).
// An include whose file cannot be found shall be reported:
// - PpCannotOpenIncludeFile at the `include directive.
// Nothing else is left in the source, so the design has no module.
//
// Source: tests/Icarus/ivltests/pr224a.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>

#include <gtest/gtest.h>

namespace hlc {

class Pr224aTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pr224a.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Pr224aTest, ReportsPpCannotOpenIncludeFile) {
  // line 2: `include "ivltests/pr224.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("ivltests/pr224.v"), 2, 1), nullptr)
      << "ivltests/pr224.v at line 2";
}

TEST_F(Pr224aTest, DesignHasNoModule) {
  // The only content of the source is the include that cannot be read.
  EXPECT_TRUE((m_design->getAllModules() == nullptr) || m_design->getAllModules()->empty());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
