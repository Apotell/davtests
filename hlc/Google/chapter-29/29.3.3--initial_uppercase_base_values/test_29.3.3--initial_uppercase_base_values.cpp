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

// IEEE 1800-2023 Sec 29.3.3: "The sequential UDP initial statement specifies the value of the
// output port when simulation begins. This statement begins with the keyword initial. The statement
// that follows shall be an assignment statement that assigns a single-bit literal value to the
// output port." Syntax 29-1: sequential_body ::= [ udp_initial_statement ] table sequential_entry {
// sequential_entry } endtable; udp_initial_statement ::= initial output_port_identifier = init_val
// ; init_val ::= 1'b0 | 1'b1 | 1'bx | 1'bX | 1'B0 | 1'B1 | 1'Bx | 1'BX | 1 | 0.
//
// Table 29-2 lists only "1'b1, 1'b0, 1'bx, 1, 0", but the formal syntax (init_val) also names the
// uppercase forms, so they are legal. Checked: four one-line sequential UDPs, each with the initial
// statement "initial q = V;" for one of the values V with an uppercase base 'B: each UDP, its rows,
// and an initial statement that assigns V to the output declaration q; the file compiles without
// errors.
// Source: tests/Google/chapter-29/29.3.3--initial_uppercase_base_values.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/io_decl.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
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

class InitialUppercaseBaseValuesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.3--initial_uppercase_base_values.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // The UDP definition 'name'.
  static const hldb::UdpDefn *getUdp(std::string_view name) {
    return hldb::findByName<hldb::UdpDefn>(name, m_design->getAllUdps());
  }

  // Text of a constant, a reference, or a min:typ:max expression.
  static std::string exprText(const hldb::Any *expr) {
    if (const hldb::Constant *const c = any_cast<hldb::Constant>(expr)) return std::string(c->getDecompile());
    if (const hldb::RefObj *const r = any_cast<hldb::RefObj>(expr)) return std::string(r->getName());
    if (const hldb::Operation *const op = any_cast<hldb::Operation>(expr)) {
      if ((op->getOpType() == vpiMinTypMaxOp) && (op->getOperands() != nullptr)) {
        std::string text;
        for (const hldb::Any *const o : *op->getOperands()) text += (text.empty() ? "" : ":") + exprText(o);
        return text;
      }
    }
    return "?";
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

  // The procedural assignment of the initial statement of 'udp', or null.
  static const hldb::Assignment *initialAssign(const hldb::UdpDefn *udp) {
    if ((udp == nullptr) || (udp->getInitial() == nullptr)) return nullptr;
    return any_cast<hldb::Assignment>(udp->getInitial()->getStmt());
  }

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

// UDP 'name' is a one-line sequential UDP on 'line' with the ports (q, d) and the row "b : ? : -", and its
// initial statement assigns 'value' to the output declaration q.
static void expectInitialValue(std::string_view name, uint32_t line, std::string_view value) {
  InitialUppercaseBaseValuesTest::expectUdp(name, line, line, vpiSeqPrim, {{"q", vpiOutput}, {"d", vpiInput}},
                                            {"b : ? : -"});
  const hldb::UdpDefn *const d = InitialUppercaseBaseValuesTest::getUdp(name);
  ASSERT_NE(d, nullptr) << name;
  const hldb::Assignment *const a = InitialUppercaseBaseValuesTest::initialAssign(d);
  ASSERT_NE(a, nullptr) << name;
  const hldb::RefObj *const lhs = any_cast<hldb::RefObj>(a->getLhs());
  ASSERT_NE(lhs, nullptr) << name;
  EXPECT_EQ(lhs->getActual(), hldb::findByName<hldb::IODecl>("q", d->getIODecls())) << name;
  EXPECT_EQ(InitialUppercaseBaseValuesTest::exprText(a->getRhs()), value) << name;
}

// B0: the initial statement of u_b0 assigns 1'B0 to the output q.
TEST_F(InitialUppercaseBaseValuesTest, InitialValueB0) { expectInitialValue("u_b0", 29, "1'B0"); }

// B1: the initial statement of u_b1 assigns 1'B1 to the output q.
TEST_F(InitialUppercaseBaseValuesTest, InitialValueB1) { expectInitialValue("u_b1", 30, "1'B1"); }

// B2: the initial statement of u_bx assigns 1'Bx to the output q.
TEST_F(InitialUppercaseBaseValuesTest, InitialValueBX) { expectInitialValue("u_bx", 31, "1'Bx"); }

// B3: the initial statement of u_bxu assigns 1'BX to the output q.
TEST_F(InitialUppercaseBaseValuesTest, InitialValueBXU) { expectInitialValue("u_bxu", 32, "1'BX"); }

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(InitialUppercaseBaseValuesTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
