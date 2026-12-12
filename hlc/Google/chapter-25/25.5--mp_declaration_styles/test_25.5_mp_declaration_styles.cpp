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

// Tests for tests/Google/chapter-25/25.5--mp_declaration_styles.sv
// Expected results follow IEEE 1800-2023 (25.5, 25.5.1-25.5.5, 25.10, 23.3.3, 37); they are
// not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - bus_if has 6 modports: mp_one, mp_two_a, mp_two_b, mp_shared, mp_repeat, mp_multi_line
//   - CHK1: mp_one = (input a, output b)
//   - CHK2: mp_two_a = (input a) and mp_two_b = (output a) come from one modport statement (line 37)
//   - CHK3: 'input a, b, output c, d' -- b and d take the direction written before them
//   - CHK4: repeating the direction per signal gives the same list as CHK3
//   - CHK5: a list split over lines 47-50 gives the same list; each entry keeps its own line
//   - No errors: the whole file is legal
// Not checked:
//   - Nothing intentionally left out
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: mp_declaration_styles
//  19  :description: different ways of writing a modport declaration
//  20  :tags: 25.5
//  21  */
//  22
//  23  // Checks in this file:
//  24  //   CHK1: one modport per modport statement
//  25  //   CHK2: two modports in a single modport statement separated by comma
//  26  //   CHK3: several signals sharing one direction: input a, b
//  27  //   CHK4: direction keyword repeated per signal: input a, input b
//  28  //   CHK5: modport list split over several lines
//  29
//  30  interface bus_if;
//  31    logic a, b, c, d;
//  32
//  33    // CHK1
//  34    modport mp_one (input a, output b);
//  35
//  36    // CHK2
//  37    modport mp_two_a (input a), mp_two_b (output a);
//  38
//  39    // CHK3
//  40    modport mp_shared (input a, b, output c, d);
//  41
//  42    // CHK4
//  43    modport mp_repeat (input a, input b, output c, output d);
//  44
//  45    // CHK5
//  46    modport mp_multi_line (
//  47      input  a,
//  48             b,
//  49      output c,
//  50             d
//  51    );
//  52  endinterface
//  53
//  54  module top;
//  55    bus_if u_if();
//  56  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class MpDeclarationStylesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.5--mp_declaration_styles.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Interface definition 'name'; an extern interface header (25.3) is skipped in favor of the declaration.
  static const hldb::Interface *getInterface(std::string_view name) {
    if (m_design->getAllInterfaces() != nullptr) {
      for (const hldb::Interface *const i : *m_design->getAllInterfaces()) {
        if ((i->getDefName() == name) && !i->getExtern()) return i;
      }
    }
    return hldb::findByDefName<hldb::Interface>(name, m_design->getAllInterfaces());
  }

  static const hldb::Modport *getModport(const hldb::Interface *ifc, std::string_view name) {
    return (ifc == nullptr) ? nullptr : hldb::findByName<hldb::Modport>(name, ifc->getModports());
  }

  // The modport lists exactly 'entries' (name, direction), in order (25.5 modport_ports_declaration).
  static void expectEntries(const hldb::Modport *mp, const std::vector<std::pair<const char *, int32_t>> &entries,
                            std::string_view what) {
    ASSERT_NE(mp, nullptr) << "modport " << what << " not found";
    ASSERT_NE(mp->getIODecls(), nullptr) << what;
    ASSERT_EQ(mp->getIODecls()->size(), entries.size()) << what;
    for (size_t i = 0; i < entries.size(); ++i) {
      const hldb::IODecl *const io = mp->getIODecls()->at(i);
      EXPECT_EQ(io->getName(), std::string_view(entries[i].first)) << what << " entry " << i;
      EXPECT_EQ(io->getDirection(), entries[i].second) << what << "." << entries[i].first;
    }
  }
};

TEST_F(MpDeclarationStylesTest, ModportNames) {
  const hldb::Interface *const bus = getInterface("bus_if");
  ASSERT_NE(bus, nullptr);
  ASSERT_NE(bus->getModports(), nullptr);
  EXPECT_EQ(bus->getModports()->size(), 6u);
  for (const char *const name : {"mp_one", "mp_two_a", "mp_two_b", "mp_shared", "mp_repeat", "mp_multi_line"}) {
    const hldb::Modport *const mp = getModport(bus, name);
    ASSERT_NE(mp, nullptr) << name;
    EXPECT_EQ(mp->getInterface(), bus) << name << " belongs to bus_if";
  }
  EXPECT_EQ(getModport(bus, "mp_two_a")->getStartLine(), 37u);
  EXPECT_EQ(getModport(bus, "mp_two_b")->getStartLine(), 37u) << "same modport statement";
}

TEST_F(MpDeclarationStylesTest, Entries) {
  const hldb::Interface *const bus = getInterface("bus_if");
  expectEntries(getModport(bus, "mp_one"), {{"a", vpiInput}, {"b", vpiOutput}}, "mp_one");
  expectEntries(getModport(bus, "mp_two_a"), {{"a", vpiInput}}, "mp_two_a");
  expectEntries(getModport(bus, "mp_two_b"), {{"a", vpiOutput}}, "mp_two_b");
  const std::vector<std::pair<const char *, int32_t>> abcd = {
      {"a", vpiInput}, {"b", vpiInput}, {"c", vpiOutput}, {"d", vpiOutput}};
  expectEntries(getModport(bus, "mp_shared"), abcd, "mp_shared");
  expectEntries(getModport(bus, "mp_repeat"), abcd, "mp_repeat");
  expectEntries(getModport(bus, "mp_multi_line"), abcd, "mp_multi_line");
}

// CHK5: each entry of the multi-line list is on its own line.
TEST_F(MpDeclarationStylesTest, MultiLineEntryLines) {
  const hldb::Modport *const mp = getModport(getInterface("bus_if"), "mp_multi_line");
  ASSERT_NE(mp, nullptr);
  ASSERT_NE(mp->getIODecls(), nullptr);
  ASSERT_EQ(mp->getIODecls()->size(), 4u);
  for (size_t i = 0; i < 4; ++i) EXPECT_EQ(mp->getIODecls()->at(i)->getStartLine(), 47u + i) << i;
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(MpDeclarationStylesTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
