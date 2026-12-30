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

// IEEE 1800-2023 Sec 3.13 a): "The definitions name space unifies all the non-nested module,
// primitive, program, and interface identifiers defined outside all other declarations. Once a name
// is used to define a module, primitive, program, or interface within one compilation unit, the
// name shall not be used again (in any compilation unit) to declare another non-nested module,
// primitive, program, or interface outside all other declarations." Checked: an error for a module
// named like a UDP defined before it, reported on either definition; both follow the formal syntax,
// so no syntax error is reported.
// Source: tests/Google/chapter-29/29.3--udp_module_same_name_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/design.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/udp_defn.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace hlc {

class UdpModuleSameNameErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3--udp_module_same_name_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // The UDP definition 'name'.
  static const hldb::UdpDefn *getUdp(std::string_view name) {
    return hldb::findByName<hldb::UdpDefn>(name, m_design->getAllUdps());
  }

  // True if an error (or worse) is reported on 'line' of the source under test.
  static bool errorOnLine(uint32_t line) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Error)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.3--udp_module_same_name_err.sv") &&
            (loc.m_line == line)) {
          return true;
        }
      }
    }
    return false;
  }

  // No fatal or syntax event is reported (the source follows the formal syntax).
  static void expectNoSyntaxErrors() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
  }
};

// ERR: u_same is already a primitive, so it cannot name a module.
TEST_F(UdpModuleSameNameErrTest, SameName) { EXPECT_TRUE(errorOnLine(29) || errorOnLine(28)); }

// Both definitions follow the formal syntax (the rule is semantic), so no fatal or syntax event is reported.
TEST_F(UdpModuleSameNameErrTest, Parses) { expectNoSyntaxErrors(); }

// The UDP u_same is modeled.
TEST_F(UdpModuleSameNameErrTest, Udp) {
  const hldb::UdpDefn *const d = getUdp("u_same");
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->getStartLine(), 28u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
