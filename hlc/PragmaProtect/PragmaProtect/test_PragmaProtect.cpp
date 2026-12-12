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

// Tests for tests/PragmaProtect/top.sv, compiled with -filterprotected
//
//    1  `timescale 1 ns/1 ps
//    2  module sram(CSB,WRB,ABUS,DBUS);
//    4  input CSB; input WRB; input [11:0] ABUS; inout [7:0] DBUS;   (lines 4-7)
//    9  `pragma protect begin
//   10  reg  [7:0] DBUS_driver;
//   11  wire [7:0] DBUS = DBUS_driver;
//   12  reg [7:0] ram[0:4095];  // memory cells
//   14  integer i;
//   15  initial ... (lines 15-20)
//   22  specify
//   23    $setup(ABUS,posedge WRB,10);
//   24  endspecify
//   26  always @(CSB or WRB or ABUS) ... (lines 26-48)
//   49  `pragma protect end
//   50  endmodule
//   52  `protected
//   53  module secret (a, b);
//   ...     (`pragma protect lines and a plain body)
//   69  endmodule // secret
//   70  `endprotected
//   73  `timescale 1 ns/1 ps
//   74  module sram(CSB,WRB,ABUS,DBUS);
//   76  input CSB; input WRB; input [11:0] ABUS; inout [7:0] DBUS;   (lines 76-79)
//   81  `pragma protect begin_protected
//   ...     (encrypted key and data blocks)
//  100  `pragma protect end_protected
//  101  `pragma reset protect
//  102  endmodule
//  106  module pragma_words(input opt);
//  107  `pragma my_tool begin, end, opt
//  108  `pragma my_tool opt = opt
//  109  endmodule
//
// What the standard (IEEE 1800-2023) requires:
//   - 34.4 / 22.11: "`pragma protect begin" / "`pragma protect end" only mark the text to encrypt;
//     unencrypted, that text is ordinary source and the first sram keeps all of it: DBUS_driver,
//     ram, i, the initial and always procedures and the specify block. DBUS stays an inout port
//     whose net is declared with the assignment "= DBUS_driver" (6.7).
//   - 22.11: every `pragma directive is kept with its name and its pragma expressions, in
//     source order, keywords (begin, end) included. A pragma_keyword, and an identifier
//     pragma_value, is a word whose meaning the tool named in the pragma defines: it does not
//     refer to a declaration of the design, even one of the same name in scope (the port opt).
//   - 3.13: modules share one definitions name space; a second definition of sram is an error.
//   - -filterprotected (an HLC option) drops the `protected ... `endprotected region and the
//     encrypted envelope, so the design has no module secret and the second sram has only its
//     ports.
//
// Checked (definition model, getAllModules()):
//   - SecondSramIsReported, FirstSramKeepsItsPorts, FirstSramKeepsTheProtectedText,
//     SecretIsFilteredOut, SecondSramHasOnlyPorts, PragmaDirectivesAreKept,
//     PragmaExpressionsAreKept, PragmaWordsKeepTheirOrder, PragmaWordsAreNotReferences.
// Not checked:
//   - tests/PragmaProtect/pp.top.sv and tests/PragmaProtect/svpp_all/top.sv. They are saved
//     preprocessor output (-writepp), not inputs of this test, and they differ from what top.sv
//     preprocesses to today (their $display calls have no format strings).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/directive.h>
#include <hldb/generic_directive.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/pragma_directive.h>
#include <hldb/ref_obj.h>
#include <hldb/source_file.h>
#include <hldb/specify_block.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class PragmaProtectTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PragmaProtect.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The module sram that starts on 'line'.
  static const hldb::Module *getSram(uint32_t line) {
    if (m_design->getAllModules() == nullptr) return nullptr;
    for (const hldb::Module *const m : *m_design->getAllModules()) {
      if ((m->getDefName() == std::string_view("sram")) && (m->getStartLine() == line)) return m;
    }
    return nullptr;
  }

  static void expectPorts(const hldb::Module *m) {
    ASSERT_NE(m, nullptr);
    ASSERT_NE(m->getPorts(), nullptr);
    ASSERT_EQ(m->getPorts()->size(), 4u);
    const std::pair<std::string_view, int32_t> expected[] = {
        {"CSB", vpiInput}, {"WRB", vpiInput}, {"ABUS", vpiInput}, {"DBUS", vpiInout}};
    for (size_t i = 0; i < 4; ++i) {
      EXPECT_EQ(m->getPorts()->at(i)->getName(), expected[i].first) << i;
      EXPECT_EQ(m->getPorts()->at(i)->getDirection(), expected[i].second) << expected[i].first;
    }
  }

  // The `pragma directive of top.sv that starts on 'line'.
  static const hldb::PragmaDirective *getPragma(uint32_t line) {
    const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("top.sv", m_design->getSourceFiles());
    if ((sf == nullptr) || (sf->getDirectives() == nullptr)) return nullptr;
    for (const hldb::Directive *const d : *sf->getDirectives()) {
      if (const hldb::PragmaDirective *const p = any_cast<hldb::PragmaDirective>(d)) {
        if (p->getStartLine() == line) return p;
      }
    }
    return nullptr;
  }
};

TEST_F(PragmaProtectTest, SecondSramIsReported) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, "sram", 74, 1), nullptr)
      << "3.13: sram is defined twice";
}

TEST_F(PragmaProtectTest, FirstSramKeepsItsPorts) { expectPorts(getSram(2)); }

TEST_F(PragmaProtectTest, FirstSramKeepsTheProtectedText) {
  const hldb::Module *const m = getSram(2);
  ASSERT_NE(m, nullptr);
  for (std::string_view name : {"DBUS_driver", "ram", "i"}) {
    EXPECT_NE(hldb::findByName<hldb::Variable>(name, m->getVariables()), nullptr) << name;
  }
  const hldb::Net *const dbus = hldb::findByName<hldb::Net>("DBUS", m->getNets());
  ASSERT_NE(dbus, nullptr);
  EXPECT_TRUE(dbus->getNetDeclAssign()) << "wire [7:0] DBUS = DBUS_driver";
  ASSERT_NE(m->getProcesses(), nullptr);
  ASSERT_EQ(m->getProcesses()->size(), 2u);
  EXPECT_NE(any_cast<hldb::Initial>(m->getProcesses()->at(0)), nullptr);
  EXPECT_NE(any_cast<hldb::Always>(m->getProcesses()->at(1)), nullptr);
  ASSERT_NE(m->getSpecifyBlocks(), nullptr);
  EXPECT_EQ(m->getSpecifyBlocks()->size(), 1u);
}

TEST_F(PragmaProtectTest, SecretIsFilteredOut) {
  EXPECT_EQ(hldb::findByDefName<hldb::Module>("secret", m_design->getAllModules()), nullptr)
      << "-filterprotected drops the `protected region";
}

TEST_F(PragmaProtectTest, SecondSramHasOnlyPorts) {
  const hldb::Module *const m = getSram(74);
  expectPorts(m);
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE((m->getProcesses() == nullptr) || m->getProcesses()->empty()) << "the encrypted body is dropped";
}

TEST_F(PragmaProtectTest, PragmaDirectivesAreKept) {
  const std::pair<uint32_t, std::string_view> pragmas[] = {
      {9, "protect"}, {49, "protect"}, {100, "protect"}, {101, "reset"}};
  for (const std::pair<uint32_t, std::string_view> &p : pragmas) {
    const hldb::PragmaDirective *const d = getPragma(p.first);
    ASSERT_NE(d, nullptr) << "line " << p.first;
    EXPECT_EQ(d->getName(), p.second) << "line " << p.first;
  }
}

TEST_F(PragmaProtectTest, PragmaExpressionsAreKept) {
  const std::pair<uint32_t, std::string_view> pragmas[] = {
      {9, "begin"}, {49, "end"}, {100, "end_protected"}, {101, "protect"}};
  for (const std::pair<uint32_t, std::string_view> &p : pragmas) {
    const hldb::PragmaDirective *const d = getPragma(p.first);
    ASSERT_NE(d, nullptr) << "line " << p.first;
    ASSERT_NE(d->getExprs(), nullptr) << "line " << p.first;
    ASSERT_EQ(d->getExprs()->size(), 1u) << "line " << p.first;
    EXPECT_EQ(d->getExprs()->at(0)->getName(), p.second) << "line " << p.first;
  }
}

// 22.11: `pragma my_tool begin, end, opt (line 107) keeps its three pragma_expressions in source
// order; the keywords begin and end are pragma_keywords like any other.
TEST_F(PragmaProtectTest, PragmaWordsKeepTheirOrder) {
  const hldb::PragmaDirective *const d = getPragma(107);
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->getName(), std::string_view("my_tool"));
  ASSERT_NE(d->getExprs(), nullptr);
  ASSERT_EQ(d->getExprs()->size(), 3u);
  const std::string_view expected[] = {"begin", "end", "opt"};
  for (size_t i = 0; i < 3; ++i) {
    EXPECT_EQ(d->getExprs()->at(i)->getName(), expected[i]) << i;
  }
}

// 22.11: a pragma_keyword, and an identifier pragma_value, is a word the tool named in the pragma
// gives its meaning, not a reference to the design. opt on lines 107 and 108 does not refer to the
// port opt of pragma_words, though that port is in scope.
TEST_F(PragmaProtectTest, PragmaWordsAreNotReferences) {
  const hldb::PragmaDirective *const list = getPragma(107);
  ASSERT_NE(list, nullptr);
  ASSERT_NE(list->getExprs(), nullptr);
  ASSERT_EQ(list->getExprs()->size(), 3u);
  const hldb::RefObj *const word = any_cast<hldb::RefObj>(list->getExprs()->at(2));
  ASSERT_NE(word, nullptr) << "line 107: opt";
  EXPECT_EQ(word->getActual(), nullptr) << "line 107: opt is a pragma word";

  // `pragma my_tool opt = opt: a pragma_keyword = pragma_value pair.
  const hldb::PragmaDirective *const pair = getPragma(108);
  ASSERT_NE(pair, nullptr);
  ASSERT_NE(pair->getExprs(), nullptr);
  ASSERT_EQ(pair->getExprs()->size(), 1u);
  const hldb::Assignment *const a = any_cast<hldb::Assignment>(pair->getExprs()->at(0));
  ASSERT_NE(a, nullptr) << "line 108: opt = opt";
  const hldb::RefObj *const keyword = any_cast<hldb::RefObj>(a->getLhs());
  ASSERT_NE(keyword, nullptr);
  EXPECT_EQ(keyword->getName(), std::string_view("opt"));
  EXPECT_EQ(keyword->getActual(), nullptr) << "line 108: the pragma_keyword opt";
  const hldb::RefObj *const value = any_cast<hldb::RefObj>(a->getRhs());
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getName(), std::string_view("opt"));
  EXPECT_EQ(value->getActual(), nullptr) << "line 108: the pragma_value opt";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
