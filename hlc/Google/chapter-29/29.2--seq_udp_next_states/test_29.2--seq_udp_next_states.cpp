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

// IEEE 1800-2023 Sec 29.2: "Each UDP has exactly one output, which can be in one of three states:
// 0, 1, or x. The high-impedance value z is not supported. In sequential UDPs, the output always
// has the same value as the internal state." Sec 29.3.6 (Table 29-1): "-" (no change) is "Permitted
// only in the output field of a sequential UDP." Checked: a sequential UDP whose next states are 0,
// 1, x and "-": every row as written, and the output is a reg; the file compiles without errors.
// Source: tests/Google/chapter-29/29.2--seq_udp_next_states.sv

#include <hlc/Common/ISession.h>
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
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class SeqUdpNextStatesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.2--seq_udp_next_states.hlc"}); }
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

  // The port declarations of 'udp' in order: name and direction.
  static std::vector<std::pair<std::string, int32_t>> ioDecls(const hldb::UdpDefn *udp) {
    std::vector<std::pair<std::string, int32_t>> result;
    if ((udp == nullptr) || (udp->getIODecls() == nullptr)) return result;
    for (const hldb::IODecl *const io : *udp->getIODecls()) {
      result.emplace_back(std::string(io->getName()), io->getDirection());
    }
    return result;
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

  // UDP 'name' exists, spans the lines 'first' (primitive) to 'last' (endprimitive), has primitive type
  // 'primType', the port declarations 'io' in header order and the table rows 'table' in order.
  static void expectUdp(std::string_view name, uint32_t first, uint32_t last, int32_t primType,
                        const std::vector<std::pair<std::string, int32_t>> &io, const std::vector<std::string> &table) {
    const hldb::UdpDefn *const d = getUdp(name);
    ASSERT_NE(d, nullptr) << name;
    EXPECT_EQ(d->getStartLine(), first) << name;
    EXPECT_EQ(d->getEndLine(), last) << name;
    EXPECT_EQ(d->getPrimType(), primType) << name;
    EXPECT_EQ(ioDecls(d), io) << name;
    EXPECT_EQ(rows(d), table) << name;
  }

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

using IoList = std::vector<std::pair<std::string, int32_t>>;

// CHK1: the rows end in 0, 1, x and -.
TEST_F(SeqUdpNextStatesTest, Definition) {
  expectUdp("seq_states", 27, 37, vpiSeqPrim, IoList{{"q", vpiOutput}, {"a", vpiInput}, {"b", vpiInput}},
            {"0 0 : ? : 0", "1 1 : ? : 1", "0 1 : ? : x", "1 0 : ? : -"});
}

// CHK1: "reg q;" makes the output q a reg.
TEST_F(SeqUdpNextStatesTest, OutputIsReg) { EXPECT_TRUE(outputIsReg(getUdp("seq_states"), "q")); }

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(SeqUdpNextStatesTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
