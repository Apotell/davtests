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

// Tests for tests/Google/chapter-25/25.5--mp_err_write_input.sv
// Expected results follow IEEE 1800-2023 (25.5, 23.3.3); they are not taken from any HLC log.
// Each error is checked with the event HLC defines for the rule, at the position of the written port.
//
// What to check: see the ERR list in the source below.
// Checked:
//   - Modport rd lists clk, a, b, cnt as inputs; writing any of them through the modport is illegal
//     (23.3.3 / 25.5: assignments to input ports are illegal) -> CompAssignmentToInputPort for the port:
//   - ERR1 line 39 assign p.a; ERR2 line 44 always_comb p.b = ...; ERR3 line 49 p.a <= ...;
//   - ERR4 line 54 initial p.b = ...; ERR5 line 59 p.cnt++
//   - Model: rd lists clk, a, b, cnt, all input
// Not checked:
//   - The diagnostics' wording; the LRM requires an error, not a particular message
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: mp_err_write_input
//  19  :description: writing to signals that the modport declares as input
//  20  :should_fail_because: a modport input variable shall not be written from the module
//  21  :tags: 25.5
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: continuous assign to an input modport variable
//  26  //   ERR2: always_comb assignment to an input modport variable
//  27  //   ERR3: always_ff non-blocking assignment to an input modport variable
//  28  //   ERR4: blocking assignment in initial to an input modport variable
//  29  //   ERR5: increment operator on an input modport variable
//  30
//  31  interface bus_if(input logic clk);
//  32    logic a, b;
//  33    int   cnt;
//  34    modport rd (input clk, a, b, cnt);
//  35  endinterface
//  36
//  37  // ERR1
//  38  module m1(bus_if.rd p);
//  39    assign p.a = 1'b0;
//  40  endmodule
//  41
//  42  // ERR2
//  43  module m2(bus_if.rd p);
//  44    always_comb p.b = 1'b1;
//  45  endmodule
//  46
//  47  // ERR3
//  48  module m3(bus_if.rd p);
//  49    always_ff @(posedge p.clk) p.a <= ~p.a;
//  50  endmodule
//  51
//  52  // ERR4
//  53  module m4(bus_if.rd p);
//  54    initial p.b = 1'b0;
//  55  endmodule
//  56
//  57  // ERR5
//  58  module m5(bus_if.rd p);
//  59    initial p.cnt++;
//  60  endmodule
//  61
//  62  module top;
//  63    logic clk;
//  64    bus_if b(clk);
//  65    m1 u1(b);
//  66    m2 u2(b);
//  67    m3 u3(b);
//  68    m4 u4(b);
//  69    m5 u5(b);
//  70  endmodule
// clang-format on

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/modport.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class MpErrWriteInputTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.5--mp_err_write_input.hlc"}); }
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

// ERR1: assign p.a = 1'b0;
TEST_F(MpErrWriteInputTest, ContinuousAssignToInputIsRejected) {
  EXPECT_NE(findEvent(EventType::CompAssignmentToInputPort, "p.a", 39, 10), nullptr)
      << "line 39: a is an input of modport rd";
}

// ERR2: always_comb p.b = 1'b1;
TEST_F(MpErrWriteInputTest, AlwaysCombWriteToInputIsRejected) {
  EXPECT_NE(findEvent(EventType::CompAssignmentToInputPort, "p.b", 44, 15), nullptr)
      << "line 44: b is an input of modport rd";
}

// ERR3: always_ff ... p.a <= ~p.a;
TEST_F(MpErrWriteInputTest, NonblockingWriteToInputIsRejected) {
  EXPECT_NE(findEvent(EventType::CompAssignmentToInputPort, "p.a", 49, 30), nullptr)
      << "line 49: a is an input of modport rd";
}

// ERR4: initial p.b = 1'b0;
TEST_F(MpErrWriteInputTest, BlockingWriteToInputIsRejected) {
  EXPECT_NE(findEvent(EventType::CompAssignmentToInputPort, "p.b", 54, 11), nullptr)
      << "line 54: b is an input of modport rd";
}

// ERR5: initial p.cnt++;
TEST_F(MpErrWriteInputTest, IncrementOfInputIsRejected) {
  EXPECT_NE(findEvent(EventType::CompAssignmentToInputPort, "p.cnt", 59, 11), nullptr)
      << "line 59: cnt is an input of modport rd";
}

TEST_F(MpErrWriteInputTest, ModportRd) {
  expectEntries(getModport(getInterface("bus_if"), "rd"),
                {{"clk", vpiInput}, {"a", vpiInput}, {"b", vpiInput}, {"cnt", vpiInput}}, "rd");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
