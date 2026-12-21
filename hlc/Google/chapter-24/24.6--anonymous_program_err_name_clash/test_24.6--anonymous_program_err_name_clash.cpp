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

// A function declared in an anonymous program and again in the enclosing package (IEEE 1800-2023
// Sec 24.6):
//
//   package pkg;
//     program;
//       function int value();       // line 26
//         return 1;
//       endfunction
//     endprogram
//     function int value();         // ERR, line 30
//       return 2;
//     endfunction
//   endpackage
//
// The items of an anonymous program share the name space of the enclosing package (Sec 24.6), so the
// second function value is a redeclaration and shall be an error.
//
// Source: tests/Google/chapter-24/24.6--anonymous_program_err_name_clash.sv

#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/package.h>
#include <hldb/program.h>
#include <hldb/task_func.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class AnonymousProgramErrNameClashTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_err_name_clash.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPackage() {
    return hldb::findByDefName<hldb::Package>("pkg", m_design->getAllPackages());
  }
};

TEST_F(AnonymousProgramErrNameClashTest, ReportsRedeclarationOfValue) {
  // line 30: function int value();  -- value is already declared at line 26, in the anonymous program.
  const Event *const event = findEvent(EventType::CompMultiplyDefinedTaskFunc, std::string_view("value"), 30, 3);
  ASSERT_NE(event, nullptr) << "value redeclared at line 30";
  ASSERT_GE(event->getArguments().size(), 2u) << "the event shall point to the previous definition";
  EXPECT_EQ(event->getArguments()[1].m_line, 26u);
  EXPECT_EQ(event->getArguments()[1].m_column, 5u);
}

TEST_F(AnonymousProgramErrNameClashTest, FirstValueBelongsToTheAnonymousProgram) {
  const hldb::Package *const pkg = getPackage();
  ASSERT_NE(pkg, nullptr) << "package 'pkg' not found";
  ASSERT_NE(pkg->getTaskFuncs(), nullptr);
  const hldb::Function *inside = nullptr;
  const hldb::Function *outside = nullptr;
  for (const hldb::TaskFunc *const tf : *pkg->getTaskFuncs()) {
    if ((tf->getName() != "value") || (tf->getAnyType() != hldb::AnyType::Function)) continue;
    if (tf->getAnonymousProgram()) {
      inside = static_cast<const hldb::Function *>(tf);
    } else {
      outside = static_cast<const hldb::Function *>(tf);
    }
  }
  ASSERT_NE(inside, nullptr) << "the value of the anonymous program (line 26) not found";
  EXPECT_EQ(inside->getStartLine(), 26u);
  ASSERT_NE(outside, nullptr) << "the value of the package (line 30) not found";
  EXPECT_EQ(outside->getStartLine(), 30u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
