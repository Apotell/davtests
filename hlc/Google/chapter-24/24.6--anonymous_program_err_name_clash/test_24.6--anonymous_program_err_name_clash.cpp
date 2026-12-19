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

// IEEE 1800-2023 Sec 24.6 (p.779): "Items declared in an anonymous program share the same name space as the
// package or compilation-unit scope in which they are declared." Sec 3.13 (p.58): "Within a name space, it
// shall be illegal to redeclare a name already declared by a prior declaration." The NOTE in Sec 24.6 states
// this case: "attempting to declare another identifier with the same name outside the anonymous program block
// will generate an error." So function value of the anonymous program (line 26) belongs to package pkg, and
// the second function value of pkg (line 30) redeclares it.
// Source: tests/Google/chapter-24/24.6--anonymous_program_err_name_clash.sv
//   24  package pkg;
//   25    program;
//   26      function int value();
//   27        return 1;
//   28      endfunction
//   29    endprogram
//   30    function int value();  // ERR: value is already declared in the package name space
//   31      return 2;
//   32    endfunction
//   33  endpackage

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/package.h>
#include <hldb/task_func.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class AnonymousProgramErrNameClashTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_err_name_clash.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The redeclaration is reported on the second function value (line 30).
TEST_F(AnonymousProgramErrNameClashTest, SecondValueIsARedeclaration) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedTaskFunc, "value", 30, 3), nullptr)
      << "line 30: value is already declared in package pkg by the anonymous program";
}

// The first function value is declared in the anonymous program and belongs to package pkg. Both functions
// named value are in pkg; the one from the anonymous program is picked by that property, not by position.
TEST_F(AnonymousProgramErrNameClashTest, FirstValueBelongsToPackage) {
  const hldb::Package *const pkg = hldb::findByDefName<hldb::Package>("pkg", m_design->getAllPackages());
  ASSERT_NE(pkg, nullptr) << "package pkg not found";
  ASSERT_NE(pkg->getTaskFuncs(), nullptr) << "package pkg has no subroutines";
  const hldb::Function *fromProgram = nullptr;
  size_t count = 0;
  for (const hldb::TaskFunc *const taskFunc : *pkg->getTaskFuncs()) {
    const hldb::Function *const function = any_cast<hldb::Function>(taskFunc);
    if ((function != nullptr) && (function->getName() == std::string_view("value")) &&
        function->getAnonymousProgram()) {
      fromProgram = function;
      ++count;
    }
  }
  ASSERT_EQ(count, 1u) << "24.6: exactly one function value is declared in the anonymous program";
  EXPECT_EQ(fromProgram->getParent(), pkg);
  EXPECT_EQ(fromProgram->getStartLine(), 26u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
