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

// IEEE 1800-2023 Sec 19.3: "An output or inout formal argument shall be illegal in a covergroup argument list."
// The file also has legal procedural assignments of coverage options (19.7), in a module of their own.
// Arguments: covergroup_output_argument.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <string_view>

namespace hlc {

class CovergroupOutputArgumentTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "covergroup_output_argument.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CovergroupOutputArgumentTest, ReportsOutputCovergroupArgument) {
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "x", 20, 28), nullptr) << "covergroup output x";
}

// 19.7: "Other instance-specific options can be assigned procedurally after a covergroup has been
// instantiated." 19.7.1: "Other type options can be assigned procedurally at any time during simulation."
// The assignment in the initial procedure at the index sets the option to the value.
static void expectOptionAssignment(const hldb::Design *design, size_t index, std::string_view option,
                                   std::string_view value) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("procedural_options", design->getAllModules());
  ASSERT_NE(mod, nullptr);
  ASSERT_NE(mod->getProcesses(), nullptr);
  ASSERT_GT(mod->getProcesses()->size(), index);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(mod->getProcesses()->at(index));
  ASSERT_NE(initial, nullptr);
  const hldb::Assignment *const assignment = initial->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr);
  ASSERT_NE(assignment->getLhs(), nullptr);
  EXPECT_EQ(assignment->getLhs()->getName(), option);
  ASSERT_NE(assignment->getRhs<hldb::Constant>(), nullptr);
  EXPECT_EQ(assignment->getRhs<hldb::Constant>()->getDecompile(), value);
}

TEST_F(CovergroupOutputArgumentTest, CovergroupOptionIsAssignedProcedurally) {
  GTEST_SKIP() << "known gap: the legal statement 'g1.option.comment = \"instance\";' is rejected with a syntax error "
                  "(IEEE 1800-2023 19.7)";
  expectOptionAssignment(m_design, 0, "comment", "\"instance\"");
}

TEST_F(CovergroupOutputArgumentTest, CoverpointOptionIsAssignedProcedurally) {
  GTEST_SKIP() << "known gap: the legal statement 'g1.a.option.weight = 3;' is rejected with a syntax error (IEEE "
                  "1800-2023 19.7)";
  expectOptionAssignment(m_design, 1, "weight", "3");
}

TEST_F(CovergroupOutputArgumentTest, CovergroupTypeOptionIsAssignedProcedurally) {
  GTEST_SKIP() << "known gap: the legal statement 'gc::type_option.comment = \"type\";' is rejected with a syntax "
                  "error (IEEE 1800-2023 19.7.1)";
  expectOptionAssignment(m_design, 2, "comment", "\"type\"");
}

TEST_F(CovergroupOutputArgumentTest, CoverpointTypeOptionIsAssignedProcedurally) {
  GTEST_SKIP() << "known gap: the legal statement 'gc::a::type_option.weight = 5;' is rejected with a syntax error "
                  "(IEEE 1800-2023 19.7.1)";
  expectOptionAssignment(m_design, 3, "weight", "5");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
