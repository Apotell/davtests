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

// Tests for tests/Google/chapter-25/25.6--mp_err_specify_and_ports.sv
// Expected results follow IEEE 1800-2023 (25.4, 25.6, 25.7, 25.7.2-25.7.4, 23.2.2, 37); they
// are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - ERR1: '(ch.d => ch.q)' with d a ref modport signal -> CompIllegalSpecifyPath naming d at 38:9 (25.6:
//     a ref port cannot be used as a terminal in a specify block)
//   - ERR2: $setup on the ref signal ch.d -> CompIllegalSpecifyTerminal naming d at 45:12
//   - ERR3: '(ch.q => ch.c)' -- a path from an output to an input -> CompIllegalSpecifyPath naming q at
//     52:9 (a path source must be an input or inout, its destination an output or inout)
//   - ERR4: ch.hidden is not in modport flop -> CompModportMemberNotListed naming hidden at 59:17
//   - Model: flop = (input c, ref d, output q)
// Not checked:
//   - The diagnostic codes are HLC's choice; each test uses the code HLC defines for the rule
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: mp_err_specify_and_ports
//  19  :description: illegal uses of modport signals as module terminals and ports
//  20  :should_fail_because: ref ports cannot be specify terminals and path directions and terminals must follow the modport
//  21  :tags: 25.6
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: ref modport signal used as a specify path terminal
//  26  //   ERR2: ref modport signal used in a $setup timing check
//  27  //   ERR3: path from a modport output to a modport input (reversed direction)
//  28  //   ERR4: specify path to a signal not listed in the modport
//  29
// clang-format on
//  30  interface itf;
//  31    logic c, d, q, hidden;
//  32    modport flop (input c, ref d, output q);
//  33  endinterface
//  34
//  35  // ERR1
//  36  module m1(itf.flop ch);
//  37    specify
//  38      (ch.d => ch.q) = 1;
//  39    endspecify
//  40  endmodule
//  41
//  42  // ERR2
//  43  module m2(itf.flop ch);
//  44    specify
//  45      $setup(ch.d, posedge ch.c, 1);
//  46    endspecify
//  47  endmodule
//  48
//  49  // ERR3
//  50  module m3(itf.flop ch);
//  51    specify
//  52      (ch.q => ch.c) = 1;
//  53    endspecify
//  54  endmodule
//  55
//  56  // ERR4
//  57  module m4(itf.flop ch);
//  58    specify
//  59      (ch.c => ch.hidden) = 1;
//  60    endspecify
//  61  endmodule
//  62
//  63  module top;
//  64    itf u();
//  65    m1 u1(u);
//  66    m2 u2(u);
//  67    m3 u3(u);
//  68    m4 u4(u);
//  69  endmodule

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
#include <hldb/function.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/hldb_vpi_user.h>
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
#include <hldb/task.h>
#include <hldb/task_func.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class MpErrSpecifyAndPortsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.6--mp_err_specify_and_ports.hlc"}); }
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

// ERR1: (ch.d => ch.q) = 1; with ref d
TEST_F(MpErrSpecifyAndPortsTest, RefSignalAsPathTerminalIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalSpecifyPath, "d", 38, 9), nullptr)
      << "a ref port cannot be a path terminal";
}

// ERR2: $setup(ch.d, posedge ch.c, 1); with ref d
TEST_F(MpErrSpecifyAndPortsTest, RefSignalInTimingCheckIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalSpecifyTerminal, "d", 45, 12), nullptr)
      << "a ref port cannot be a timing-check terminal";
}

// ERR3: (ch.q => ch.c) = 1;
TEST_F(MpErrSpecifyAndPortsTest, OutputToInputPathIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalSpecifyPath, "q", 52, 9), nullptr)
      << "a path cannot go from an output to an input";
}

// ERR4: (ch.c => ch.hidden) = 1;
TEST_F(MpErrSpecifyAndPortsTest, PathToHiddenSignalIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportMemberNotListed, "hidden", 59, 17), nullptr)
      << "hidden is not in modport flop";
}

TEST_F(MpErrSpecifyAndPortsTest, ModportFlop) {
  expectEntries(getModport(getInterface("itf"), "flop"), {{"c", vpiInput}, {"d", vpiRef}, {"q", vpiOutput}}, "flop");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
