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
// Arguments: dbginit_mon.v.hlc
// Source: tests/UtdSV/dbginit_mon.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class DbginitMonVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "dbginit_mon.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(DbginitMonVTest, ReportsUnsupportedTypespec) {
  // line 232: dbginit_inst #(1) cmp_dbginit1 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (pcx_arb0_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(1) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 232, 4), nullptr)
      << "dbginit_inst at line 232";
  // line 233: dbginit_inst #(1) cmp_dbginit2 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (pcx_arb1_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(2) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 233, 4), nullptr)
      << "dbginit_inst at line 233";
  // line 234: dbginit_inst #(1) cmp_dbginit3 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (pcx_arb2_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(3) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 234, 4), nullptr)
      << "dbginit_inst at line 234";
  // line 235: dbginit_inst #(1) cmp_dbginit4 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (pcx_arb3_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(4) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 235, 4), nullptr)
      << "dbginit_inst at line 235";
  // line 236: dbginit_inst #(1) cmp_dbginit5 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (pcx_arb4_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(5) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 236, 4), nullptr)
      << "dbginit_inst at line 236";
  // line 238: dbginit_inst #(1) cmp_dbginit6 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (ccx_arb0_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(6) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 238, 4), nullptr)
      << "dbginit_inst at line 238";
  // line 239: dbginit_inst #(1) cmp_dbginit7 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (ccx_arb1_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(7) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 239, 4), nullptr)
      << "dbginit_inst at line 239";
  // line 240: dbginit_inst #(1) cmp_dbginit8 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (ccx_arb2_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(8) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 240, 4), nullptr)
      << "dbginit_inst at line 240";
  // line 241: dbginit_inst #(1) cmp_dbginit9 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (ccx_arb3_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(9) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 241, 4), nullptr)
      << "dbginit_inst at line 241";
  // line 242: dbginit_inst #(1) cmp_dbginit10 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (ccx_arb4_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(10) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 242, 4), nullptr)
      << "dbginit_inst at line 242";
  // line 243: dbginit_inst #(1) cmp_dbginit11 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (ccx_arb5_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(11) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 243, 4), nullptr)
      << "dbginit_inst at line 243";
  // line 244: dbginit_inst #(1) cmp_dbginit12 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (ccx_arb6_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(12) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 244, 4), nullptr)
      << "dbginit_inst at line 244";
  // line 245: dbginit_inst #(1) cmp_dbginit13 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (ccx_arb7_dir), .expected (1'b1),.cnt_val(cmp_cnt), .mon_num(13) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 245, 4), nullptr)
      << "dbginit_inst at line 245";
  // line 247: dbginit_inst #(4) cmp_dbginit14 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_dircnt), .expected (4'b0),.cnt_val(cmp_cnt), .mon_num(14) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 247, 4), nullptr)
      << "dbginit_inst at line 247";
  // line 248: dbginit_inst #(4) cmp_dbginit15 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_dircnt), .expected (4'b0),.cnt_val(cmp_cnt), .mon_num(15) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 248, 4), nullptr)
      << "dbginit_inst at line 248";
  // line 249: dbginit_inst #(4) cmp_dbginit16 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_dircnt), .expected (4'b0),.cnt_val(cmp_cnt), .mon_num(16) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 249, 4), nullptr)
      << "dbginit_inst at line 249";
  // line 250: dbginit_inst #(4) cmp_dbginit17 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_dircnt), .expected (4'b0),.cnt_val(cmp_cnt), .mon_num(17) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 250, 4), nullptr)
      << "dbginit_inst at line 250";
  // line 252: dbginit_inst #(7) cmp_dbginit18 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_tcnt), .expected (7'b0),.cnt_val(cmp_cnt), .mon_num(18) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 252, 4), nullptr)
      << "dbginit_inst at line 252";
  // line 253: dbginit_inst #(7) cmp_dbginit19 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_tcnt), .expected (7'b0),.cnt_val(cmp_cnt), .mon_num(19) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 253, 4), nullptr)
      << "dbginit_inst at line 253";
  // line 254: dbginit_inst #(7) cmp_dbginit20( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_tcnt), .expected (7'b0),.cnt_val(cmp_cnt), .mon_num(20) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 254, 4), nullptr)
      << "dbginit_inst at line 254";
  // line 255: dbginit_inst #(7) cmp_dbginit21 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_tcnt), .expected (7'b0),.cnt_val(cmp_cnt), .mon_num(21) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 255, 4), nullptr)
      << "dbginit_inst at line 255";
  // line 257: dbginit_inst #(10) cmp_dbginit22 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_didx), .expected (10'b0),.cnt_val(cmp_cnt), .mon_num(22) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 257, 4), nullptr)
      << "dbginit_inst at line 257";
  // line 258: dbginit_inst #(10) cmp_dbginit23 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_didx), .expected (10'b0),.cnt_val(cmp_cnt), .mon_num(23) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 258, 4), nullptr)
      << "dbginit_inst at line 258";
  // line 259: dbginit_inst #(10) cmp_dbginit24 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_didx), .expected (10'b0),.cnt_val(cmp_cnt), .mon_num(24) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 259, 4), nullptr)
      << "dbginit_inst at line 259";
  // line 260: dbginit_inst #(10) cmp_dbginit25 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_didx), .expected (10'b0),.cnt_val(cmp_cnt), .mon_num(25) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 260, 4), nullptr)
      << "dbginit_inst at line 260";
  // line 262: dbginit_inst #(32) cmp_dbginit26 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_scrbcntr), .expected (32'b0),.cnt_val(cmp_cnt), .mon_num(26) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 262, 4), nullptr)
      << "dbginit_inst at line 262";
  // line 263: dbginit_inst #(32) cmp_dbginit27 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_scrbcntr), .expected (32'b0),.cnt_val(cmp_cnt), .mon_num(27) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 263, 4), nullptr)
      << "dbginit_inst at line 263";
  // line 264: dbginit_inst #(32) cmp_dbginit28 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_scrbcntr), .expected (32'b0),.cnt_val(cmp_cnt), .mon_num(28) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 264, 4), nullptr)
      << "dbginit_inst at line 264";
  // line 265: dbginit_inst #(32) cmp_dbginit29 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_scrbcntr), .expected (32'b0),.cnt_val(cmp_cnt), .mon_num(29) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 265, 4), nullptr)
      << "dbginit_inst at line 265";
  // line 267: dbginit_inst #(4) cmp_dbginit30 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_pickst), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(30) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 267, 4), nullptr)
      << "dbginit_inst at line 267";
  // line 268: dbginit_inst #(4) cmp_dbginit31 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_pickst), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(31) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 268, 4), nullptr)
      << "dbginit_inst at line 268";
  // line 269: dbginit_inst #(4) cmp_dbginit32 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_pickst), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(32) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 269, 4), nullptr)
      << "dbginit_inst at line 269";
  // line 270: dbginit_inst #(4) cmp_dbginit33 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_pickst), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(33) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 270, 4), nullptr)
      << "dbginit_inst at line 270";
  // line 272: dbginit_inst #(4) cmp_dbginit34 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_l2rdst), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(34) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 272, 4), nullptr)
      << "dbginit_inst at line 272";
  // line 273: dbginit_inst #(4) cmp_dbginit35 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_l2rdst), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(35) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 273, 4), nullptr)
      << "dbginit_inst at line 273";
  // line 274: dbginit_inst #(4) cmp_dbginit36 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_l2rdst), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(36) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 274, 4), nullptr)
      << "dbginit_inst at line 274";
  // line 275: dbginit_inst #(4) cmp_dbginit37 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_l2rdst), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(37) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 275, 4), nullptr)
      << "dbginit_inst at line 275";
  // line 276: dbginit_inst #(7) cmp_dbginit38 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_scbacnt), .expected (7'b0),.cnt_val(cmp_cnt), .mon_num(38) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 276, 4), nullptr)
      << "dbginit_inst at line 276";
  // line 277: dbginit_inst #(7) cmp_dbginit39 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_scbacnt), .expected (7'b0),.cnt_val(cmp_cnt), .mon_num(39) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 277, 4), nullptr)
      << "dbginit_inst at line 277";
  // line 278: dbginit_inst #(7) cmp_dbginit40 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_scbacnt), .expected (7'b0),.cnt_val(cmp_cnt), .mon_num(40) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 278, 4), nullptr)
      << "dbginit_inst at line 278";
  // line 279: dbginit_inst #(7) cmp_dbginit41 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_scbacnt), .expected (7'b0),.cnt_val(cmp_cnt), .mon_num(41) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 279, 4), nullptr)
      << "dbginit_inst at line 279";
  // line 280: dbginit_inst #(4) cmp_dbginit42 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_scbfcnt), .expected (4'b0),.cnt_val(cmp_cnt), .mon_num(42) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 280, 4), nullptr)
      << "dbginit_inst at line 280";
  // line 281: dbginit_inst #(4) cmp_dbginit43 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_scbfcnt), .expected (4'b0),.cnt_val(cmp_cnt), .mon_num(43) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 281, 4), nullptr)
      << "dbginit_inst at line 281";
  // line 282: dbginit_inst #(4) cmp_dbginit44 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_scbfcnt), .expected (4'b0),.cnt_val(cmp_cnt), .mon_num(44) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 282, 4), nullptr)
      << "dbginit_inst at line 282";
  // line 283: dbginit_inst #(4) cmp_dbginit45 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_scbfcnt), .expected (4'b0),.cnt_val(cmp_cnt), .mon_num(45) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 283, 4), nullptr)
      << "dbginit_inst at line 283";
  // line 285: dbginit_inst #(4) cmp_dbginit46 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_lrust), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(46) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 285, 4), nullptr)
      << "dbginit_inst at line 285";
  // line 286: dbginit_inst #(4) cmp_dbginit47 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_lrust), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(47) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 286, 4), nullptr)
      << "dbginit_inst at line 286";
  // line 287: dbginit_inst #(4) cmp_dbginit48 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_lrust), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(48) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 287, 4), nullptr)
      << "dbginit_inst at line 287";
  // line 288: dbginit_inst #(4) cmp_dbginit49 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_lrust), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(49) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 288, 4), nullptr)
      << "dbginit_inst at line 288";
  // line 290: dbginit_inst #(3) cmp_dbginit50 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_tad0), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(50) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 290, 4), nullptr)
      << "dbginit_inst at line 290";
  // line 291: dbginit_inst #(3) cmp_dbginit51 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_tad1), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(51) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 291, 4), nullptr)
      << "dbginit_inst at line 291";
  // line 292: dbginit_inst #(3) cmp_dbginit52 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_tad2), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(52) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 292, 4), nullptr)
      << "dbginit_inst at line 292";
  // line 293: dbginit_inst #(3) cmp_dbginit53 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_tad3), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(53) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 293, 4), nullptr)
      << "dbginit_inst at line 293";
  // line 294: dbginit_inst #(3) cmp_dbginit54 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_tad0), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(54) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 294, 4), nullptr)
      << "dbginit_inst at line 294";
  // line 295: dbginit_inst #(3) cmp_dbginit55 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_tad1), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(55) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 295, 4), nullptr)
      << "dbginit_inst at line 295";
  // line 296: dbginit_inst #(3) cmp_dbginit56 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_tad2), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(56) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 296, 4), nullptr)
      << "dbginit_inst at line 296";
  // line 297: dbginit_inst #(3) cmp_dbginit57 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_tad3), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(57) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 297, 4), nullptr)
      << "dbginit_inst at line 297";
  // line 298: dbginit_inst #(3) cmp_dbginit58 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_tad0), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(58) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 298, 4), nullptr)
      << "dbginit_inst at line 298";
  // line 299: dbginit_inst #(3) cmp_dbginit59 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_tad1), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(59) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 299, 4), nullptr)
      << "dbginit_inst at line 299";
  // line 300: dbginit_inst #(3) cmp_dbginit60 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_tad2), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(60) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 300, 4), nullptr)
      << "dbginit_inst at line 300";
  // line 301: dbginit_inst #(3) cmp_dbginit61 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_tad3), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(61) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 301, 4), nullptr)
      << "dbginit_inst at line 301";
  // line 302: dbginit_inst #(3) cmp_dbginit62 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_tad0), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(62) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 302, 4), nullptr)
      << "dbginit_inst at line 302";
  // line 303: dbginit_inst #(3) cmp_dbginit63 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_tad1), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(63) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 303, 4), nullptr)
      << "dbginit_inst at line 303";
  // line 304: dbginit_inst #(3) cmp_dbginit64 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_tad2), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(64) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 304, 4), nullptr)
      << "dbginit_inst at line 304";
  // line 305: dbginit_inst #(3) cmp_dbginit65 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_tad3), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(65) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 305, 4), nullptr)
      << "dbginit_inst at line 305";
  // line 307: dbginit_inst #(4) cmp_dbginit66 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_qd0st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(66) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 307, 4), nullptr)
      << "dbginit_inst at line 307";
  // line 308: dbginit_inst #(4) cmp_dbginit67 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_qd1st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(67) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 308, 4), nullptr)
      << "dbginit_inst at line 308";
  // line 309: dbginit_inst #(4) cmp_dbginit68 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_qd2st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(68) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 309, 4), nullptr)
      << "dbginit_inst at line 309";
  // line 310: dbginit_inst #(3) cmp_dbginit69 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc0_qdst), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(69) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 310, 4), nullptr)
      << "dbginit_inst at line 310";
  // line 312: dbginit_inst #(4) cmp_dbginit70 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_qd0st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(70) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 312, 4), nullptr)
      << "dbginit_inst at line 312";
  // line 313: dbginit_inst #(4) cmp_dbginit71 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_qd1st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(71) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 313, 4), nullptr)
      << "dbginit_inst at line 313";
  // line 314: dbginit_inst #(4) cmp_dbginit72 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_qd2st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(72) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 314, 4), nullptr)
      << "dbginit_inst at line 314";
  // line 315: dbginit_inst #(3) cmp_dbginit73 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc1_qdst), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(73) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 315, 4), nullptr)
      << "dbginit_inst at line 315";
  // line 316: dbginit_inst #(4) cmp_dbginit74 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_qd0st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(74) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 316, 4), nullptr)
      << "dbginit_inst at line 316";
  // line 317: dbginit_inst #(4) cmp_dbginit75 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_qd1st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(75) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 317, 4), nullptr)
      << "dbginit_inst at line 317";
  // line 318: dbginit_inst #(4) cmp_dbginit76 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_qd2st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(76) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 318, 4), nullptr)
      << "dbginit_inst at line 318";
  // line 319: dbginit_inst #(3) cmp_dbginit77 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc2_qdst), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(77) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 319, 4), nullptr)
      << "dbginit_inst at line 319";
  // line 320: dbginit_inst #(4) cmp_dbginit78 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_qd0st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(78) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 320, 4), nullptr)
      << "dbginit_inst at line 320";
  // line 321: dbginit_inst #(4) cmp_dbginit79 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_qd1st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(79) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 321, 4), nullptr)
      << "dbginit_inst at line 321";
  // line 322: dbginit_inst #(4) cmp_dbginit80 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_qd2st), .expected (4'b1),.cnt_val(cmp_cnt), .mon_num(80) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 322, 4), nullptr)
      << "dbginit_inst at line 322";
  // line 323: dbginit_inst #(3) cmp_dbginit81 ( .rst (cmp_rst), .clk (cmp_clk), .dbginit (cmp_dbginit), .actual
  // (sc3_qdst), .expected (3'b1),.cnt_val(cmp_cnt), .mon_num(81) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 323, 4), nullptr)
      << "dbginit_inst at line 323";
  // line 392: dbginit_inst #(33) dram_dbginit1 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q0scbad), .expected (33'b0),.cnt_val(dram_cnt), .mon_num(130) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 392, 4), nullptr)
      << "dbginit_inst at line 392";
  // line 393: dbginit_inst #(9) dram_dbginit2 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q0scbca), .expected ( 9'b0),.cnt_val(dram_cnt), .mon_num(131) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 393, 4), nullptr)
      << "dbginit_inst at line 393";
  // line 394: dbginit_inst #(1) dram_dbginit3 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q0scbrk), .expected ( 1'b0),.cnt_val(dram_cnt), .mon_num(132) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 394, 4), nullptr)
      << "dbginit_inst at line 394";
  // line 395: dbginit_inst #(15) dram_dbginit4 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q0scbrs), .expected (15'b0),.cnt_val(dram_cnt), .mon_num(133) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 395, 4), nullptr)
      << "dbginit_inst at line 395";
  // line 396: dbginit_inst #(1) dram_dbginit5 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q0scbsk), .expected ( 1'b0),.cnt_val(dram_cnt), .mon_num(134) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 396, 4), nullptr)
      << "dbginit_inst at line 396";
  // line 397: dbginit_inst #(3) dram_dbginit6 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q0scbbk), .expected ( 3'b0),.cnt_val(dram_cnt), .mon_num(135) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 397, 4), nullptr)
      << "dbginit_inst at line 397";
  // line 398: dbginit_inst #(33) dram_dbginit7 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q1scbad), .expected (33'b0),.cnt_val(dram_cnt), .mon_num(136) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 398, 4), nullptr)
      << "dbginit_inst at line 398";
  // line 399: dbginit_inst #(9) dram_dbginit8 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q1scbca), .expected ( 9'b0),.cnt_val(dram_cnt), .mon_num(137) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 399, 4), nullptr)
      << "dbginit_inst at line 399";
  // line 400: dbginit_inst #(1) dram_dbginit9 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q1scbrk), .expected ( 1'b0),.cnt_val(dram_cnt), .mon_num(138) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 400, 4), nullptr)
      << "dbginit_inst at line 400";
  // line 401: dbginit_inst #(15) dram_dbginit10 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q1scbrs), .expected (15'b0),.cnt_val(dram_cnt), .mon_num(139) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 401, 4), nullptr)
      << "dbginit_inst at line 401";
  // line 402: dbginit_inst #(1) dram_dbginit11 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q1scbsk), .expected ( 1'b0),.cnt_val(dram_cnt), .mon_num(140) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 402, 4), nullptr)
      << "dbginit_inst at line 402";
  // line 403: dbginit_inst #(3) dram_dbginit12 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr02_q1scbbk), .expected ( 3'b0),.cnt_val(dram_cnt), .mon_num(141) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 403, 4), nullptr)
      << "dbginit_inst at line 403";
  // line 404: dbginit_inst #(33) dram_dbginit13 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q0scbad), .expected (33'b0),.cnt_val(dram_cnt), .mon_num(142) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 404, 4), nullptr)
      << "dbginit_inst at line 404";
  // line 405: dbginit_inst #(9) dram_dbginit14 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q0scbca), .expected ( 9'b0),.cnt_val(dram_cnt), .mon_num(143) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 405, 4), nullptr)
      << "dbginit_inst at line 405";
  // line 406: dbginit_inst #(1) dram_dbginit15 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q0scbrk), .expected ( 1'b0),.cnt_val(dram_cnt), .mon_num(144) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 406, 4), nullptr)
      << "dbginit_inst at line 406";
  // line 407: dbginit_inst #(15) dram_dbginit16 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q0scbrs), .expected (15'b0),.cnt_val(dram_cnt), .mon_num(145) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 407, 4), nullptr)
      << "dbginit_inst at line 407";
  // line 408: dbginit_inst #(1) dram_dbginit17 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q0scbsk), .expected ( 1'b0),.cnt_val(dram_cnt), .mon_num(146) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 408, 4), nullptr)
      << "dbginit_inst at line 408";
  // line 409: dbginit_inst #(3) dram_dbginit18 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q0scbbk), .expected ( 3'b0),.cnt_val(dram_cnt), .mon_num(147) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 409, 4), nullptr)
      << "dbginit_inst at line 409";
  // line 410: dbginit_inst #(33) dram_dbginit19 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q1scbad), .expected (33'b0),.cnt_val(dram_cnt), .mon_num(148) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 410, 4), nullptr)
      << "dbginit_inst at line 410";
  // line 411: dbginit_inst #(9) dram_dbginit20 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q1scbca), .expected ( 9'b0),.cnt_val(dram_cnt), .mon_num(149) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 411, 4), nullptr)
      << "dbginit_inst at line 411";
  // line 412: dbginit_inst #(1) dram_dbginit21 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q1scbrk), .expected ( 1'b0),.cnt_val(dram_cnt), .mon_num(150) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 412, 4), nullptr)
      << "dbginit_inst at line 412";
  // line 413: dbginit_inst #(15) dram_dbginit22 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q1scbrs), .expected (15'b0),.cnt_val(dram_cnt), .mon_num(151) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 413, 4), nullptr)
      << "dbginit_inst at line 413";
  // line 414: dbginit_inst #(1) dram_dbginit23 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q1scbsk), .expected ( 1'b0),.cnt_val(dram_cnt), .mon_num(152) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 414, 4), nullptr)
      << "dbginit_inst at line 414";
  // line 415: dbginit_inst #(3) dram_dbginit24 ( .rst(dram_rst), .clk (dram_clk), .dbginit (dram_dbginit), .actual
  // (dr13_q1scbbk), .expected ( 3'b0),.cnt_val(dram_cnt), .mon_num(153) );
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dbginit_inst"), 415, 4), nullptr)
      << "dbginit_inst at line 415";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
