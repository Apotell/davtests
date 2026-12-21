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

// An attribute instance on a program declaration (IEEE 1800-2023 Sec 24.3, Sec 5.12):
//
//   (* testbench = "yes" *)
//   program test;
//     initial $display("attribute");
//   endprogram
//
// The source is legal: it shall compile without errors. The attribute is attached to the program it
// precedes (program_ansi_header and program_nonansi_header start with { attribute_instance }, Syntax 24-1)
// and holds the name testbench with the value "yes".
//
// Source: tests/Google/chapter-24/24.3--program_attribute.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/attribute.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/program.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramAttributeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_attribute.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }
};

TEST_F(ProgramAttributeTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramAttributeTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramAttributeTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 24: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 24, 9), nullptr)
      << "test at line 24";
}

TEST_F(ProgramAttributeTest, AttributeIsAttachedToTheProgram) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>("testbench", program->getAttributes());
  ASSERT_NE(attribute, nullptr) << "attribute 'testbench' not found on program 'test'";
  const hldb::Constant *const value = attribute->getValue<hldb::Constant>();
  ASSERT_NE(value, nullptr) << "the attribute shall have a constant value";
  EXPECT_EQ(value->getConstType(), vpiStringConst);
  EXPECT_EQ(value->getDecompile(), std::string_view("\"yes\""));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
