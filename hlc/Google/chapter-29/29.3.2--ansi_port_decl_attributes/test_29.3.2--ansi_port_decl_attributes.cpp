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

// IEEE 1800-2023 Sec 29.3.2: "UDPs shall contain input and output port declarations. The output
// port declaration begins with the keyword output, followed by one output port name. The input port
// declaration begins with the keyword input, followed by one or more input port names." Syntax
// 29-1: udp_output_declaration ::= { attribute_instance } output port_identifier | {
// attribute_instance } output reg port_identifier [ = constant_expression ]; udp_input_declaration
// ::= { attribute_instance } input list_of_udp_port_identifiers; udp_reg_declaration ::= {
// attribute_instance } reg variable_identifier. The same port declarations make up the ANSI port
// list (udp_declaration_port_list ::= udp_output_declaration , udp_input_declaration { ,
// udp_input_declaration }). Checked: the attributes (* keep *) on "output y" and (* pin = 2 *) on
// "input a, b" are attached to those port declarations (both a and b get the input's attribute);
// the port declarations and the rows; the file compiles without errors.
// Source: tests/Google/chapter-29/29.3.2--ansi_port_decl_attributes.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/attribute.h>
#include <hldb/constant.h>
#include <hldb/design.h>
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

class AnsiPortDeclAttributesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.2--ansi_port_decl_attributes.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // The UDP definition 'name'.
  static const hldb::UdpDefn *getUdp(std::string_view name) {
    return hldb::findByName<hldb::UdpDefn>(name, m_design->getAllUdps());
  }

  // The attributes of port declaration 'port' of 'udp' in order, each as its name, followed by "=" and the
  // value when it has one.
  static std::vector<std::string> ioAttributes(const hldb::UdpDefn *udp, std::string_view port) {
    std::vector<std::string> result;
    const hldb::IODecl *const io = (udp == nullptr) ? nullptr : hldb::findByName<hldb::IODecl>(port, udp->getIODecls());
    if ((io == nullptr) || (io->getAttributes() == nullptr)) return result;
    for (const hldb::Attribute *const a : *io->getAttributes()) {
      result.emplace_back(std::string(a->getName()) +
                          ((a->getValue() == nullptr) ? "" : "=" + exprText(a->getValue())));
    }
    return result;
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

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

using IoList = std::vector<std::pair<std::string, int32_t>>;
using Strings = std::vector<std::string>;

// The UDP has the ports y (output), a and b (inputs) and its four rows.
TEST_F(AnsiPortDeclAttributesTest, Definition) {
  expectUdp("u_xor", 27, 34, vpiCombPrim, IoList{{"y", vpiOutput}, {"a", vpiInput}, {"b", vpiInput}},
            {"0 0 : 0", "0 1 : 1", "1 0 : 1", "1 1 : 0"});
}

// CHK: the output declaration y carries keep.
// keep has no value; a tool may model it without one or with its default value 1 (Sec 5.12).
TEST_F(AnsiPortDeclAttributesTest, OutputAttribute) {
  const Strings attrs = ioAttributes(getUdp("u_xor"), "y");
  ASSERT_EQ(attrs.size(), 1u);
  EXPECT_TRUE((attrs[0] == "keep") || (attrs[0] == "keep=1")) << attrs[0];
}

// CHK: the input declaration lists a and b, so both carry pin = 2.
TEST_F(AnsiPortDeclAttributesTest, InputAttributes) {
  EXPECT_EQ(ioAttributes(getUdp("u_xor"), "a"), Strings({"pin=2"}));
  EXPECT_EQ(ioAttributes(getUdp("u_xor"), "b"), Strings({"pin=2"}));
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(AnsiPortDeclAttributesTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
