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

// IEEE 1800-2023 Sec 29.3, Syntax 29-1: udp_nonansi_declaration and udp_ansi_declaration begin with
// "{ attribute_instance } primitive". Sec 5.12: "An attribute_instance can appear in the
// SystemVerilog description as a prefix attached to a declaration, a module item, a statement, or a
// port connection." Checked: two attribute instances before a UDP definition: the definition
// carries both attributes, in order, with the value of cell_kind; the file compiles without errors.
// Source: tests/Google/chapter-29/29.3--udp_attribute_instance.sv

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

class UdpAttributeInstanceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3--udp_attribute_instance.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // The UDP definition 'name'.
  static const hldb::UdpDefn *getUdp(std::string_view name) {
    return hldb::findByName<hldb::UdpDefn>(name, m_design->getAllUdps());
  }

  // The attributes of 'udp' in order, each as its name, followed by "=" and the value when it has one.
  static std::vector<std::string> attributes(const hldb::UdpDefn *udp) {
    std::vector<std::string> result;
    if ((udp == nullptr) || (udp->getAttributes() == nullptr)) return result;
    for (const hldb::Attribute *const a : *udp->getAttributes()) {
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

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

using IoList = std::vector<std::pair<std::string, int32_t>>;

// CHK2: u_attr is a combinational UDP with the output y and the input a, ending on endprimitive (where it
// starts is not checked: the attribute instances are part of the declaration production).
TEST_F(UdpAttributeInstanceTest, Definition) {
  const hldb::UdpDefn *const d = getUdp("u_attr");
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->getEndLine(), 38u);
  EXPECT_EQ(d->getPrimType(), vpiCombPrim);
  EXPECT_EQ(ioDecls(d), (IoList{{"y", vpiOutput}, {"a", vpiInput}}));
  EXPECT_EQ(rows(d), std::vector<std::string>({"0 : 1", "1 : 0"}));
}

// CHK1: the definition carries the attributes cell_kind (with the value "inv") and keep, in order.
TEST_F(UdpAttributeInstanceTest, Attributes) {
  const std::vector<std::string> attrs = attributes(getUdp("u_attr"));
  ASSERT_EQ(attrs.size(), 2u);
  EXPECT_EQ(attrs[0], "cell_kind=\"inv\"");
  // keep has no value; a tool may model it without one or with its default value 1 (Sec 5.12).
  EXPECT_TRUE((attrs[1] == "keep") || (attrs[1] == "keep=1")) << attrs[1];
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(UdpAttributeInstanceTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
