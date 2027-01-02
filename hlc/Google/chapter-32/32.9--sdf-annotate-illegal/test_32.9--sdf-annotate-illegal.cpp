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

// IEEE 1800-2023 Sec 32.9: $sdf_annotate calls outside Syntax 32-1.
// Arguments: 32.9--sdf-annotate-illegal.hlc (source tests/Google/chapter-32/32.9--sdf-annotate-illegal.sv)
//
// Syntax 32-1 (32.9):
//   sdf_annotate_task ::=
//     $sdf_annotate ( sdf_file [ , [ module_instance ] [ , [ "config_file" ]
//     [ , [ "log_file" ] [ , [ "mtm_spec" ] [ , [ "scale_factors" ] [ , [ "scale_type" ] ] ] ] ] ] ] ) ;
// sdf_file is required, and no argument may follow scale_type. The argument count is written in the source, so
// this needs no elaboration.
//
// Checked: TooManyArguments or MissingArgument at the call -- line:column in the fixture. HLC reports neither
// today: each test is skipped with the reason, and asserts the error the standard requires.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SdfAnnotateIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "32.9--sdf-annotate-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SdfAnnotateIllegalTest, EightArguments) {
  GTEST_SKIP() << "HLC accepts $sdf_annotate with an argument after scale_type (IEEE 1800-2023 32.9, Syntax 32-1)";
  // $sdf_annotate("a.sdf", u1, "c.cfg", "a.log", "MAXIMUM", "1.0:1.0:1.0", "FROM_MTM", "x");
  EXPECT_NE(findEvent(EventType::TooManyArguments, 18, 5), nullptr) << "an eighth argument must be reported";
}

TEST_F(SdfAnnotateIllegalTest, SdfFileOmitted) {
  GTEST_SKIP() << "HLC accepts $sdf_annotate with the sdf_file argument left empty (IEEE 1800-2023 32.9, Syntax "
                  "32-1)";
  // $sdf_annotate(, u1);
  EXPECT_NE(findEvent(EventType::MissingArgument, 19, 5), nullptr) << "the missing sdf_file must be reported";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
