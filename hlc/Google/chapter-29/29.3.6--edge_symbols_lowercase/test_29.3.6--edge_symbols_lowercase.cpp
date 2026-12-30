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

// IEEE 1800-2023 Sec 29.3.6, Table 29-1 (UDP table symbols):
//   0: Logic 0. 1: Logic 1.
//   x: Unknown; "Permitted in the input and output fields of all UDPs and in the current state
//     field of sequential UDPs."
//   ?: Iteration of 0, 1, and x; "Not permitted in output field."
//   b: Iteration of 0 and 1; "Permitted in the input fields of all UDPs and in the current state
//     field of sequential UDPs. Not permitted in the output field."
//   -: No change; "Permitted only in the output field of a sequential UDP."
//   (vw): Value change from v to w; "v and w can be any one of 0, 1, x, ?, or b, and are only
//     permitted in the input field."
//   *: Same as (??); "Any value change on input." r: Same as (01). f: Same as (10).
//   p: Iteration of (01), (0x), and (x1). n: Iteration of (10), (1x), and (x0).
// Syntax 29-1: current_state ::= level_symbol; next_state ::= output_symbol | -; output_symbol ::=
// 0 | 1 | x | X; level_symbol ::= 0 | 1 | x | X | ? | b | B; edge_indicator ::= ( level_symbol
// level_symbol ) | edge_symbol; edge_symbol ::= r | R | f | F | p | P | n | N | *. Sec 29.6 asks
// for the output of every edge to be specified, but also says "All unspecified transitions default
// to the output value x." (its own d_edge_ff example leaves (x1) and (1x) unspecified), so a table
// that leaves edges unspecified is legal. Checked: a UDP with r, f and * rows and a UDP with p, n
// and * rows (r and p overlap, so they are in different UDPs): each UDP, its ports and the rows as
// written; the file compiles without errors.
// Source: tests/Google/chapter-29/29.3.6--edge_symbols_lowercase.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/io_decl.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/table_entry.h>
#include <hldb/udp_defn.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class EdgeSymbolsLowercaseTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.6--edge_symbols_lowercase.hlc"}); }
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

// R, F, STAR: the rows of u_rf are modeled as written.
TEST_F(EdgeSymbolsLowercaseTest, RisingFalling) {
  expectUdp("u_rf", 30, 37, vpiSeqPrim, IoList{{"q", vpiOutput}, {"clk", vpiInput}, {"d", vpiInput}},
            {"r 0 : ? : 0", "r 1 : ? : 1", "f ? : ? : -", "? * : ? : -"});
}

// P, N, STAR: the rows of u_pn are modeled as written.
TEST_F(EdgeSymbolsLowercaseTest, PotentialEdges) {
  expectUdp("u_pn", 39, 46, vpiSeqPrim, IoList{{"q", vpiOutput}, {"clk", vpiInput}, {"d", vpiInput}},
            {"p 0 : 0 : 0", "p 1 : 1 : 1", "n ? : ? : -", "? * : ? : -"});
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(EdgeSymbolsLowercaseTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
