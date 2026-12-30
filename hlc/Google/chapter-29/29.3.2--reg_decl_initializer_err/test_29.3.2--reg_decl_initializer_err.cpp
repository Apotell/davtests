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

// IEEE 1800-2023 Sec 29.3.2: "Sequential UDPs shall contain a reg declaration for the output port,
// either in addition to the output declaration, when the UDP is declared using the first form of a
// UDP header, or as part of the output_declaration." Syntax 29-1: udp_output_declaration ::= {
// attribute_instance } output port_identifier | { attribute_instance } output reg port_identifier [
// = constant_expression ]; udp_input_declaration ::= { attribute_instance } input
// list_of_udp_port_identifiers; udp_reg_declaration ::= { attribute_instance } reg
// variable_identifier. Only "output reg port_identifier" takes "= constant_expression"; a separate
// udp_reg_declaration does not (the initial value of the output is given by an initial statement,
// Sec 29.3.3). Checked: a syntax error at the '=' of "reg q = 1'b0;".
// Source: tests/Google/chapter-29/29.3.2--reg_decl_initializer_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/any.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace hlc {

class RegDeclInitializerErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.2--reg_decl_initializer_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // True if a syntax (or fatal) event is reported on 'line' of the source under test at 'column', counted
  // from 1 (a tool that counts columns from 0 reports column - 1, which is accepted as well).
  static bool syntaxErrorAt(uint32_t line, uint16_t column) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Syntax)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.3.2--reg_decl_initializer_err.sv") &&
            (loc.m_line == line) && ((loc.m_column == column) || (loc.m_column + 1 == column))) {
          return true;
        }
      }
    }
    return false;
  }
};

// ERR: the line breaks the formal syntax (Annex A), so a syntax error is reported on it. The error is reported at the
// offending token '=' (column 37).
TEST_F(RegDeclInitializerErrTest, SyntaxErrorOnErrLine) { EXPECT_TRUE(syntaxErrorAt(27, 37)); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
