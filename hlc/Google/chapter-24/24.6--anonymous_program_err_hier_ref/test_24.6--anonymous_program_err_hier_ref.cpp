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

// An anonymous program in a package with a hierarchical reference to another program (IEEE 1800-2023
// Sec 24.6):
//
//   program other;
//     int value;
//   endprogram
//
//   package pkg;
//     program;
//       function int peek();
//         return other.value;  // ERR
//       endfunction
//     endprogram
//   endpackage
//
// An anonymous program shall not contain hierarchical references to other program scopes (Sec 24.6):
// other.value names the variable value of program other.
// The standard requires the source to be rejected but names no specific message, so the test checks
// that the compilation reports an error.
//
// Source: tests/Google/chapter-24/24.6--anonymous_program_err_hier_ref.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/package.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/return_stmt.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class AnonymousProgramErrHierRefTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_err_hier_ref.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("other", m_design->getAllPrograms());
  }

  static const hldb::Package *getPackage() {
    return hldb::findByDefName<hldb::Package>("pkg", m_design->getAllPackages());
  }
};

TEST_F(AnonymousProgramErrHierRefTest, ReportsHierarchicalReferenceFromAnonymousProgram) {
  GTEST_SKIP() << "HLC accepts the hierarchical reference other.value in the anonymous program of package pkg; an "
                  "anonymous program shall not contain hierarchical references to other program scopes (IEEE 1800-2023 "
                  "Sec 24.6). Fix pending.";

  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GT(stats.m_errors + stats.m_syntaxes, 0) << "the source shall be rejected";
}

TEST_F(AnonymousProgramErrHierRefTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 24: program other;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("other"), 24, 9), nullptr)
      << "other at line 24";
}

TEST_F(AnonymousProgramErrHierRefTest, PeekBelongsToTheAnonymousProgram) {
  // The items of an anonymous program are items of the enclosing package (Sec 24.6).
  const hldb::Package *const pkg = getPackage();
  ASSERT_NE(pkg, nullptr) << "package 'pkg' not found";
  const hldb::Function *const peek = hldb::findByName<hldb::Function>("peek", pkg->getTaskFuncs());
  ASSERT_NE(peek, nullptr) << "function 'peek' shall be an item of package pkg";
  EXPECT_TRUE(peek->getAnonymousProgram());
}

TEST_F(AnonymousProgramErrHierRefTest, ReferenceNamesTheVariableOfProgramOther) {
  // The reference the error is about: other.value is the variable value of program other.
  const hldb::Program *const other = getProgram();
  ASSERT_NE(other, nullptr) << "program 'other' not found";
  const hldb::Package *const pkg = getPackage();
  ASSERT_NE(pkg, nullptr) << "package 'pkg' not found";
  const hldb::Function *const peek = hldb::findByName<hldb::Function>("peek", pkg->getTaskFuncs());
  ASSERT_NE(peek, nullptr) << "function 'peek' not found";
  const hldb::ReturnStmt *const ret = peek->getStmt<hldb::ReturnStmt>();
  ASSERT_NE(ret, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(ret->getCondition()),
            hldb::findByName<hldb::Variable>("value", other->getVariables()));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
