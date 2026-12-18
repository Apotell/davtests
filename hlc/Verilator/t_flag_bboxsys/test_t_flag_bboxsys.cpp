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
// Arguments: t_flag_bboxsys.hlc
// Source: tests/Verilator/t_flag_bboxsys.v
//
// CompUndefinedSystemFunction: the called system task is neither one the standard defines nor one
// registered by the user, so the call cannot be resolved (Sec 20.1, 21).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TFlagBboxsysTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_flag_bboxsys.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TFlagBboxsysTest, ReportsCompUndefinedSystemFunction) {
  // line 9: $unknown_sys_task_call_to_be_bbox("blah");
  EXPECT_NE(
      findEvent(EventType::CompUndefinedSystemFunction, std::string_view("unknown_sys_task_call_to_be_bbox"), 9, 7),
      nullptr)
      << "unknown_sys_task_call_to_be_bbox at line 9";
  // line 10: $unkown_sys_task_call_noarg;
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("unkown_sys_task_call_noarg"), 10, 7),
            nullptr)
      << "unkown_sys_task_call_noarg at line 10";
  // line 11: a = $unknown_sys_func_call(23);
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("unknown_sys_func_call"), 11, 11),
            nullptr)
      << "unknown_sys_func_call at line 11";
  // line 12: a = $unknown_sys_func_call_noarg;
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("unknown_sys_func_call_noarg"), 12, 11),
            nullptr)
      << "unknown_sys_func_call_noarg at line 12";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
