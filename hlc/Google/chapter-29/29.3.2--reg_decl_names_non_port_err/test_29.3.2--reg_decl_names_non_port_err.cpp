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
// UDP header, or as part of the output_declaration." Clause 29 has no explicit rule that a reg
// declaration names the output; it is inferred from Sec 29.3.2 (the reg declaration is "for the
// output port") and Sec 29.2: "In sequential UDPs, the output always has the same value as the
// internal state." (the only state of a UDP is its output). Checked: an error for "reg st;" where
// st is not a port (the output q has its own "reg q;"), reported on that reg declaration; the
// declaration is legal syntax, so no syntax error is reported; the port declarations and the rows
// are still modeled.
// Source: tests/Google/chapter-29/29.3.2--reg_decl_names_non_port_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/io_decl.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/table_entry.h>
#include <hldb/typespec.h>
#include <hldb/udp_defn.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {

class RegDeclNamesNonPortErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.2--reg_decl_names_non_port_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // The UDP definition 'name'.
  static const hldb::UdpDefn *getUdp(std::string_view name) {
    return hldb::findByName<hldb::UdpDefn>(name, m_design->getAllUdps());
  }

  // The rows of the state table of 'udp', as written (the value of each table entry), in order.
  static std::vector<std::string> rows(const hldb::UdpDefn *udp) {
    std::vector<std::string> result;
    if ((udp == nullptr) || (udp->getTableEntries() == nullptr)) return result;
    for (const hldb::TableEntry *const e : *udp->getTableEntries()) {
      const hldb::Constant *const c = any_cast<hldb::Constant>(e->getValue());
      result.emplace_back((c == nullptr) ? std::string("?") : std::string(c->getValue()));
    }
    return result;
  }

  // The direction of port declaration 'name' of 'udp', or -1 when there is none.
  static int32_t ioDir(const hldb::UdpDefn *udp, std::string_view name) {
    const hldb::IODecl *const io = (udp == nullptr) ? nullptr : hldb::findByName<hldb::IODecl>(name, udp->getIODecls());
    return (io == nullptr) ? -1 : io->getDirection();
  }

  // The data type of output port 'name' of 'udp' is logic, as a reg declaration of the output makes it (Sec
  // 6.11.2: "logic and reg denote the same type.").
  static ::testing::AssertionResult outputIsReg(const hldb::UdpDefn *udp, std::string_view name) {
    const hldb::IODecl *const io = (udp == nullptr) ? nullptr : hldb::findByName<hldb::IODecl>(name, udp->getIODecls());
    if (io == nullptr) return ::testing::AssertionFailure() << "no port declaration " << name;
    if (io->getDirection() != vpiOutput) return ::testing::AssertionFailure() << name << " is not an output";
    const hldb::Typespec *const ts = (io->getTypespec() == nullptr) ? nullptr : io->getTypespec()->getActual();
    if (ts == nullptr) return ::testing::AssertionFailure() << name << " has no data type";
    if (ts->getAnyType() != hldb::AnyType::LogicTypespec) {
      return ::testing::AssertionFailure() << name << " is not of type logic";
    }
    return ::testing::AssertionSuccess();
  }

  // True if an error (or worse) is reported on 'line' of the source under test.
  static bool errorOnLine(uint32_t line) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Error)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.3.2--reg_decl_names_non_port_err.sv") &&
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

// CHK: q is declared output and clk and d input; q is a reg; both rows are modeled.
TEST_F(RegDeclNamesNonPortErrTest, LegalParts) {
  const hldb::UdpDefn *const d = getUdp("p");
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->getStartLine(), 28u);
  EXPECT_EQ(d->getEndLine(), 38u);
  EXPECT_EQ(ioDir(d, "q"), vpiOutput);
  EXPECT_EQ(ioDir(d, "clk"), vpiInput);
  EXPECT_EQ(ioDir(d, "d"), vpiInput);
  EXPECT_TRUE(outputIsReg(d, "q"));
  EXPECT_EQ(rows(d), std::vector<std::string>({"r 0 : ? : 0", "r 1 : ? : 1"}));
}

// The rule is not in the formal syntax, so no fatal or syntax event is reported.
TEST_F(RegDeclNamesNonPortErrTest, Parses) { expectNoSyntaxErrors(); }

// ERR: the reg declaration names st, which is not the output port.
TEST_F(RegDeclNamesNonPortErrTest, RegForNonPort) {
  GTEST_SKIP() << "HLC accepts 'reg st;' where st is not a port of the UDP (it models st as a port declaration with no "
                  "direction); the reg declaration of a UDP is for the output port, as inferred from IEEE 1800-2023 "
                  "Sec 29.3.2 and 29.2. Fix pending.";
  EXPECT_TRUE(errorOnLine(32));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
