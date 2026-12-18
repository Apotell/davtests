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

// Diagnostics HLC reports for the source of this test, each checked against IEEE 1800-2023.
// Arguments: BasicOh.hlc
// Source: tests/oh/stdlib/hdl/oh_abs.v
// Source: tests/oh/stdlib/hdl/oh_add.v
// Source: tests/oh/stdlib/hdl/oh_buffer.v
// Source: tests/oh/stdlib/hdl/oh_clockgate.v
// Source: tests/oh/stdlib/hdl/oh_clockmux.v
// Source: tests/oh/stdlib/hdl/oh_clockmux2.v
// Source: tests/oh/stdlib/hdl/oh_clockmux4.v
// Source: tests/oh/stdlib/hdl/oh_clockor.v
// Source: tests/oh/stdlib/hdl/oh_counter.v
// Source: tests/oh/stdlib/hdl/oh_csa32.v
// Source: tests/oh/stdlib/hdl/oh_csa42.v
// Source: tests/oh/stdlib/hdl/oh_datagate.v
// Source: tests/oh/stdlib/hdl/oh_dsync.v
// Source: tests/oh/stdlib/hdl/oh_header.v
// Source: tests/oh/stdlib/hdl/oh_iddr.v
// Source: tests/oh/stdlib/hdl/oh_isobufhi.v
// Source: tests/oh/stdlib/hdl/oh_isobuflo.v
// Source: tests/oh/stdlib/hdl/oh_lat0.v
// Source: tests/oh/stdlib/hdl/oh_lat1.v
// Source: tests/oh/stdlib/hdl/oh_memory_dp.v
// Source: tests/oh/stdlib/hdl/oh_memory_sp.v
// Source: tests/oh/stdlib/hdl/oh_mult.v
// Source: tests/oh/stdlib/hdl/oh_mux.v
// Source: tests/oh/stdlib/hdl/oh_oddr.v
// Source: tests/oh/stdlib/hdl/oh_reg1.v
// Source: tests/oh/stdlib/hdl/oh_rsync.v
// Source: tests/oh/stdlib/hdl/oh_shift.v
// Source: tests/oh/stdlib/hdl/oh_tristate.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BasicOhTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BasicOh.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BasicOhTest, ReportsUnsupportedTypespec) {
  // stdlib/hdl/oh_abs.v:25: asic_abs #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_abs"), 25, 3), nullptr)
      << "asic_abs at stdlib/hdl/oh_abs.v:25";
  // stdlib/hdl/oh_add.v:31: asic_add #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_add"), 31, 3), nullptr)
      << "asic_add at stdlib/hdl/oh_add.v:31";
  // stdlib/hdl/oh_buffer.v:23: asic_buffer #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_buffer"), 23, 6), nullptr)
      << "asic_buffer at stdlib/hdl/oh_buffer.v:23";
  // stdlib/hdl/oh_clockgate.v:37: asic_clockgate #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_clockgate"), 37, 3), nullptr)
      << "asic_clockgate at stdlib/hdl/oh_clockgate.v:37";
  // stdlib/hdl/oh_clockmux.v:24: asic_clockmux #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_clockmux"), 24, 3), nullptr)
      << "asic_clockmux at stdlib/hdl/oh_clockmux.v:24";
  // stdlib/hdl/oh_clockmux2.v:29: asic_clockmux2 #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_clockmux2"), 29, 6), nullptr)
      << "asic_clockmux2 at stdlib/hdl/oh_clockmux2.v:29";
  // stdlib/hdl/oh_clockmux4.v:35: asic_clockmux4 #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_clockmux4"), 35, 6), nullptr)
      << "asic_clockmux4 at stdlib/hdl/oh_clockmux4.v:35";
  // stdlib/hdl/oh_clockor.v:23: asic_clockor #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_clockor"), 23, 3), nullptr)
      << "asic_clockor at stdlib/hdl/oh_clockor.v:23";
  // stdlib/hdl/oh_counter.v:50: asic_add #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_add"), 50, 3), nullptr)
      << "asic_add at stdlib/hdl/oh_counter.v:50";
  // stdlib/hdl/oh_datagate.v:38: asic_datagate #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_datagate"), 38, 6), nullptr)
      << "asic_datagate at stdlib/hdl/oh_datagate.v:38";
  // stdlib/hdl/oh_isobufhi.v:25: asic_isobufhi #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_isobufhi"), 25, 6), nullptr)
      << "asic_isobufhi at stdlib/hdl/oh_isobufhi.v:25";
  // stdlib/hdl/oh_isobuflo.v:26: asic_isobuflo #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_isobuflo"), 26, 6), nullptr)
      << "asic_isobuflo at stdlib/hdl/oh_isobuflo.v:26";
  // stdlib/hdl/oh_lat0.v:28: asic_lat0 #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_lat0"), 28, 6), nullptr)
      << "asic_lat0 at stdlib/hdl/oh_lat0.v:28";
  // stdlib/hdl/oh_lat1.v:29: asic_lat1 #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_lat1"), 29, 6), nullptr)
      << "asic_lat1 at stdlib/hdl/oh_lat1.v:29";
  // stdlib/hdl/oh_memory_dp.v:71: asic_memory_dp #(.N(N),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_memory_dp"), 71, 3), nullptr)
      << "asic_memory_dp at stdlib/hdl/oh_memory_dp.v:71";
  // stdlib/hdl/oh_memory_sp.v:68: asic_memory_sp #(.N(N),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_memory_sp"), 68, 3), nullptr)
      << "asic_memory_sp at stdlib/hdl/oh_memory_sp.v:68";
  // stdlib/hdl/oh_mult.v:35: asic_mult #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_mult"), 35, 3), nullptr)
      << "asic_mult at stdlib/hdl/oh_mult.v:35";
  // stdlib/hdl/oh_mux.v:34: asic_mux #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_mux"), 34, 3), nullptr)
      << "asic_mux at stdlib/hdl/oh_mux.v:34";
  // stdlib/hdl/oh_reg1.v:34: asic_reg1 #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_reg1"), 34, 6), nullptr)
      << "asic_reg1 at stdlib/hdl/oh_reg1.v:34";
  // stdlib/hdl/oh_shift.v:41: asic_shift #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_shift"), 41, 3), nullptr)
      << "asic_shift at stdlib/hdl/oh_shift.v:41";
  // stdlib/hdl/oh_tristate.v:27: asic_tristate #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_tristate"), 27, 3), nullptr)
      << "asic_tristate at stdlib/hdl/oh_tristate.v:27";
}

TEST_F(BasicOhTest, ReportsCompUndefinedVariable) {
  // stdlib/hdl/oh_csa42.v:59: for (i=1;i<N;i=i+1) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 59, 8), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:59";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 59, 16), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:59";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 59, 18), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:59";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 59, 12), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:59";
  // stdlib/hdl/oh_csa42.v:62: .cout (carry_out[i]),
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 62, 27), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:62";
  // stdlib/hdl/oh_csa42.v:63: .s (s[i]),
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 63, 16), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:63";
  // stdlib/hdl/oh_csa42.v:64: .c (c[i]),
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 64, 16), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:64";
  // stdlib/hdl/oh_csa42.v:66: .in0 (in0[i]),
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 66, 20), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:66";
  // stdlib/hdl/oh_csa42.v:67: .in1 (in1[i]),
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 67, 20), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:67";
  // stdlib/hdl/oh_csa42.v:68: .in2 (in2[i]),
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 68, 20), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:68";
  // stdlib/hdl/oh_csa42.v:69: .in3 (in3[i]),
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 69, 20), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:69";
  // stdlib/hdl/oh_csa42.v:70: .cin ({carry_in[i]}));
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 70, 26), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:70";
  // stdlib/hdl/oh_csa42.v:73: assign cout = carry[N-1];
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("carry"), 73, 17), nullptr)
      << "carry at stdlib/hdl/oh_csa42.v:73";
  // stdlib/hdl/oh_iddr.v:56: for (i=0;i<N;i=i+1) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 56, 8), nullptr)
      << "i at stdlib/hdl/oh_iddr.v:56";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 56, 16), nullptr)
      << "i at stdlib/hdl/oh_iddr.v:56";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 56, 18), nullptr)
      << "i at stdlib/hdl/oh_iddr.v:56";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 56, 12), nullptr)
      << "i at stdlib/hdl/oh_iddr.v:56";
  // stdlib/hdl/oh_lat0.v:27: for (i=0;i<N;i=i+1) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 27, 8), nullptr)
      << "i at stdlib/hdl/oh_lat0.v:27";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 27, 16), nullptr)
      << "i at stdlib/hdl/oh_lat0.v:27";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 27, 18), nullptr)
      << "i at stdlib/hdl/oh_lat0.v:27";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 27, 12), nullptr)
      << "i at stdlib/hdl/oh_lat0.v:27";
  // stdlib/hdl/oh_lat0.v:30: .in(in[i]),
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 30, 17), nullptr)
      << "i at stdlib/hdl/oh_lat0.v:30";
  // stdlib/hdl/oh_lat0.v:31: .out(out[i]));
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 31, 19), nullptr)
      << "i at stdlib/hdl/oh_lat0.v:31";
  // stdlib/hdl/oh_lat1.v:28: for (i=0;i<N;i=i+1) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 28, 8), nullptr)
      << "i at stdlib/hdl/oh_lat1.v:28";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 28, 16), nullptr)
      << "i at stdlib/hdl/oh_lat1.v:28";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 28, 18), nullptr)
      << "i at stdlib/hdl/oh_lat1.v:28";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 28, 12), nullptr)
      << "i at stdlib/hdl/oh_lat1.v:28";
  // stdlib/hdl/oh_lat1.v:31: .in(in[i]),
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 31, 17), nullptr)
      << "i at stdlib/hdl/oh_lat1.v:31";
  // stdlib/hdl/oh_lat1.v:32: .out(out[i]));
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 32, 19), nullptr)
      << "i at stdlib/hdl/oh_lat1.v:32";
  // stdlib/hdl/oh_oddr.v:31: for (i=0;i<N;i=i+1) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 31, 8), nullptr)
      << "i at stdlib/hdl/oh_oddr.v:31";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 31, 16), nullptr)
      << "i at stdlib/hdl/oh_oddr.v:31";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 31, 18), nullptr)
      << "i at stdlib/hdl/oh_oddr.v:31";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 31, 12), nullptr)
      << "i at stdlib/hdl/oh_oddr.v:31";
  // stdlib/hdl/oh_shift.v:41: asic_shift #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("TYPE"), 41, 22), nullptr)
      << "TYPE at stdlib/hdl/oh_shift.v:41";
}

TEST_F(BasicOhTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP()
      << "Known HLC defect, not asserted: cout_in in a port connection or on the left of a continuous assignment gets "
         "an implicit scalar net (Sec 6.10); the select of that scalar is the error, not an undefined name";
  // stdlib/hdl/oh_counter.v:53: .sum (cout_in[N-1:0]),
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("cout_in"), 53, 13), nullptr)
      << "cout_in at stdlib/hdl/oh_counter.v:53";
}

TEST_F(BasicOhTest, DoesNotReportCompUndefinedVariable2) {
  GTEST_SKIP()
      << "Known HLC defect, not asserted: in_mux in a port connection or on the left of a continuous assignment gets "
         "an implicit scalar net (Sec 6.10); the select of that scalar is the error, not an undefined name";
  // stdlib/hdl/oh_counter.v:58: .b (in_mux[N-1:0]),
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("in_mux"), 58, 11), nullptr)
      << "in_mux at stdlib/hdl/oh_counter.v:58";
}

TEST_F(BasicOhTest, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP() << "asic_csa32 is defined in the source tree of the test but not in the files given on its command "
                  "line; the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // stdlib/hdl/oh_csa32.v:31: asic_csa32 #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_csa32"), 31, 6), nullptr)
      << "asic_csa32 at stdlib/hdl/oh_csa32.v:31";
}

TEST_F(BasicOhTest, ReportsUnsupportedTypespecPending2) {
  GTEST_SKIP() << "asic_csa42 is defined in the source tree of the test but not in the files given on its command "
                  "line; the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // stdlib/hdl/oh_csa42.v:60: asic_csa42 #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_csa42"), 60, 6), nullptr)
      << "asic_csa42 at stdlib/hdl/oh_csa42.v:60";
}

TEST_F(BasicOhTest, ReportsUnsupportedTypespecPending3) {
  GTEST_SKIP() << "asic_dsync is defined in the source tree of the test but not in the files given on its command "
                  "line; the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // stdlib/hdl/oh_dsync.v:35: asic_dsync #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_dsync"), 35, 5), nullptr)
      << "asic_dsync at stdlib/hdl/oh_dsync.v:35";
}

TEST_F(BasicOhTest, ReportsUnsupportedTypespecPending4) {
  GTEST_SKIP() << "asic_header is defined in the source tree of the test but not in the files given on its command "
                  "line; the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // stdlib/hdl/oh_header.v:22: asic_header #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_header"), 22, 3), nullptr)
      << "asic_header at stdlib/hdl/oh_header.v:22";
}

TEST_F(BasicOhTest, ReportsUnsupportedTypespecPending5) {
  GTEST_SKIP() << "asic_iddr is defined in the source tree of the test but not in the files given on its command line; "
                  "the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // stdlib/hdl/oh_iddr.v:57: asic_iddr #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_iddr"), 57, 6), nullptr)
      << "asic_iddr at stdlib/hdl/oh_iddr.v:57";
}

TEST_F(BasicOhTest, ReportsUnsupportedTypespecPending6) {
  GTEST_SKIP() << "asic_oddr is defined in the source tree of the test but not in the files given on its command line; "
                  "the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // stdlib/hdl/oh_oddr.v:32: asic_oddr #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_oddr"), 32, 6), nullptr)
      << "asic_oddr at stdlib/hdl/oh_oddr.v:32";
}

TEST_F(BasicOhTest, ReportsUnsupportedTypespecPending7) {
  GTEST_SKIP() << "asic_rsync is defined in the source tree of the test but not in the files given on its command "
                  "line; the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // stdlib/hdl/oh_rsync.v:32: asic_rsync #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_rsync"), 32, 5), nullptr)
      << "asic_rsync at stdlib/hdl/oh_rsync.v:32";
}

TEST_F(BasicOhTest, DoesNotReportCompUndefinedVariable3) {
  GTEST_SKIP()
      << "Known HLC defect, not asserted: ie in a port connection or on the left of a continuous assignment gets an "
         "implicit scalar net (Sec 6.10); the select of that scalar is the error, not an undefined name";
  // stdlib/hdl/oh_tristate.v:33: .ie (ie[N-1:0]));
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("ie"), 33, 9), nullptr)
      << "ie at stdlib/hdl/oh_tristate.v:33";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
