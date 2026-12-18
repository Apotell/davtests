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
// Arguments: issue_00655_config_minimal.hlc
// Source: tests/YosysTests/regression/issue_00655/top.v
// Source: tests/YosysTests/regression/issue_00655/verilog/submodule/rtl/jtag_tap_spartan6.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00655ConfigMinimalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00655_config_minimal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00655ConfigMinimalTest, ReportsUnsupportedTypespec) {
  // issue_00655/top.v:9904: PLLE2_BASE #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("PLLE2_BASE"), 9904, 1), nullptr)
      << "PLLE2_BASE at issue_00655/top.v:9904";
  // issue_00655/top.v:9936: BUFG BUFG(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 9936, 1), nullptr)
      << "BUFG at issue_00655/top.v:9936";
  // issue_00655/top.v:9942: BUFG BUFG_1(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 9942, 1), nullptr)
      << "BUFG at issue_00655/top.v:9942";
  // issue_00655/top.v:9948: BUFG BUFG_2(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 9948, 1), nullptr)
      << "BUFG at issue_00655/top.v:9948";
  // issue_00655/top.v:9954: BUFG BUFG_3(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 9954, 1), nullptr)
      << "BUFG at issue_00655/top.v:9954";
  // issue_00655/top.v:9960: BUFG BUFG_4(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 9960, 1), nullptr)
      << "BUFG at issue_00655/top.v:9960";
  // issue_00655/top.v:9966: BUFG BUFG_5(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 9966, 1), nullptr)
      << "BUFG at issue_00655/top.v:9966";
  // issue_00655/top.v:9972: IDELAYCTRL IDELAYCTRL(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYCTRL"), 9972, 1), nullptr)
      << "IDELAYCTRL at issue_00655/top.v:9972";
  // issue_00655/top.v:9977: BUFR #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFR"), 9977, 1), nullptr)
      << "BUFR at issue_00655/top.v:9977";
  // issue_00655/top.v:9987: BUFG BUFG_6(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 9987, 1), nullptr)
      << "BUFG at issue_00655/top.v:9987";
  // issue_00655/top.v:9992: DNA_PORT DNA_PORT(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("DNA_PORT"), 9992, 1), nullptr)
      << "DNA_PORT at issue_00655/top.v:9992";
  // issue_00655/top.v:10000: XADC #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("XADC"), 10000, 1), nullptr)
      << "XADC at issue_00655/top.v:10000";
  // issue_00655/top.v:10046: STARTUPE2 STARTUPE2(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("STARTUPE2"), 10046, 1), nullptr)
      << "STARTUPE2 at issue_00655/top.v:10046";
  // issue_00655/top.v:10058: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10058, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10058";
  // issue_00655/top.v:10080: OBUFDS OBUFDS(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OBUFDS"), 10080, 1), nullptr)
      << "OBUFDS at issue_00655/top.v:10080";
  // issue_00655/top.v:10086: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10086, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10086";
  // issue_00655/top.v:10108: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10108, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10108";
  // issue_00655/top.v:10130: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10130, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10130";
  // issue_00655/top.v:10152: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10152, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10152";
  // issue_00655/top.v:10174: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10174, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10174";
  // issue_00655/top.v:10196: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10196, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10196";
  // issue_00655/top.v:10218: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10218, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10218";
  // issue_00655/top.v:10240: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10240, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10240";
  // issue_00655/top.v:10262: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10262, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10262";
  // issue_00655/top.v:10284: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10284, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10284";
  // issue_00655/top.v:10306: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10306, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10306";
  // issue_00655/top.v:10328: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10328, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10328";
  // issue_00655/top.v:10350: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10350, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10350";
  // issue_00655/top.v:10372: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10372, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10372";
  // issue_00655/top.v:10394: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10394, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10394";
  // issue_00655/top.v:10416: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10416, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10416";
  // issue_00655/top.v:10438: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10438, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10438";
  // issue_00655/top.v:10460: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10460, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10460";
  // issue_00655/top.v:10482: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10482, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10482";
  // issue_00655/top.v:10504: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10504, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10504";
  // issue_00655/top.v:10526: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10526, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10526";
  // issue_00655/top.v:10548: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10548, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10548";
  // issue_00655/top.v:10570: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10570, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10570";
  // issue_00655/top.v:10592: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10592, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10592";
  // issue_00655/top.v:10614: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10614, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10614";
  // issue_00655/top.v:10636: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10636, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10636";
  // issue_00655/top.v:10662: OBUFTDS OBUFTDS(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OBUFTDS"), 10662, 1), nullptr)
      << "OBUFTDS at issue_00655/top.v:10662";
  // issue_00655/top.v:10669: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10669, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10669";
  // issue_00655/top.v:10691: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10691, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10691";
  // issue_00655/top.v:10717: OBUFTDS OBUFTDS_1(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OBUFTDS"), 10717, 1), nullptr)
      << "OBUFTDS at issue_00655/top.v:10717";
  // issue_00655/top.v:10724: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10724, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10724";
  // issue_00655/top.v:10749: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 10749, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:10749";
  // issue_00655/top.v:10774: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 10774, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:10774";
  // issue_00655/top.v:10793: IOBUF IOBUF(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 10793, 1), nullptr)
      << "IOBUF at issue_00655/top.v:10793";
  // issue_00655/top.v:10800: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10800, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10800";
  // issue_00655/top.v:10825: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 10825, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:10825";
  // issue_00655/top.v:10850: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 10850, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:10850";
  // issue_00655/top.v:10869: IOBUF IOBUF_1(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 10869, 1), nullptr)
      << "IOBUF at issue_00655/top.v:10869";
  // issue_00655/top.v:10876: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10876, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10876";
  // issue_00655/top.v:10901: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 10901, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:10901";
  // issue_00655/top.v:10926: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 10926, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:10926";
  // issue_00655/top.v:10945: IOBUF IOBUF_2(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 10945, 1), nullptr)
      << "IOBUF at issue_00655/top.v:10945";
  // issue_00655/top.v:10952: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 10952, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:10952";
  // issue_00655/top.v:10977: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 10977, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:10977";
  // issue_00655/top.v:11002: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11002, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11002";
  // issue_00655/top.v:11021: IOBUF IOBUF_3(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11021, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11021";
  // issue_00655/top.v:11028: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11028, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11028";
  // issue_00655/top.v:11053: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11053, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11053";
  // issue_00655/top.v:11078: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11078, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11078";
  // issue_00655/top.v:11097: IOBUF IOBUF_4(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11097, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11097";
  // issue_00655/top.v:11104: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11104, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11104";
  // issue_00655/top.v:11129: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11129, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11129";
  // issue_00655/top.v:11154: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11154, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11154";
  // issue_00655/top.v:11173: IOBUF IOBUF_5(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11173, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11173";
  // issue_00655/top.v:11180: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11180, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11180";
  // issue_00655/top.v:11205: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11205, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11205";
  // issue_00655/top.v:11230: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11230, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11230";
  // issue_00655/top.v:11249: IOBUF IOBUF_6(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11249, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11249";
  // issue_00655/top.v:11256: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11256, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11256";
  // issue_00655/top.v:11281: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11281, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11281";
  // issue_00655/top.v:11306: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11306, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11306";
  // issue_00655/top.v:11325: IOBUF IOBUF_7(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11325, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11325";
  // issue_00655/top.v:11332: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11332, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11332";
  // issue_00655/top.v:11357: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11357, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11357";
  // issue_00655/top.v:11382: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11382, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11382";
  // issue_00655/top.v:11401: IOBUF IOBUF_8(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11401, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11401";
  // issue_00655/top.v:11408: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11408, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11408";
  // issue_00655/top.v:11433: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11433, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11433";
  // issue_00655/top.v:11458: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11458, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11458";
  // issue_00655/top.v:11477: IOBUF IOBUF_9(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11477, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11477";
  // issue_00655/top.v:11484: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11484, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11484";
  // issue_00655/top.v:11509: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11509, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11509";
  // issue_00655/top.v:11534: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11534, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11534";
  // issue_00655/top.v:11553: IOBUF IOBUF_10(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11553, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11553";
  // issue_00655/top.v:11560: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11560, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11560";
  // issue_00655/top.v:11585: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11585, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11585";
  // issue_00655/top.v:11610: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11610, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11610";
  // issue_00655/top.v:11629: IOBUF IOBUF_11(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11629, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11629";
  // issue_00655/top.v:11636: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11636, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11636";
  // issue_00655/top.v:11661: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11661, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11661";
  // issue_00655/top.v:11686: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11686, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11686";
  // issue_00655/top.v:11705: IOBUF IOBUF_12(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11705, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11705";
  // issue_00655/top.v:11712: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11712, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11712";
  // issue_00655/top.v:11737: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11737, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11737";
  // issue_00655/top.v:11762: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11762, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11762";
  // issue_00655/top.v:11781: IOBUF IOBUF_13(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11781, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11781";
  // issue_00655/top.v:11788: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11788, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11788";
  // issue_00655/top.v:11813: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11813, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11813";
  // issue_00655/top.v:11838: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11838, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11838";
  // issue_00655/top.v:11857: IOBUF IOBUF_14(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11857, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11857";
  // issue_00655/top.v:11864: OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OSERDESE2"), 11864, 1), nullptr)
      << "OSERDESE2 at issue_00655/top.v:11864";
  // issue_00655/top.v:11889: ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ISERDESE2"), 11889, 1), nullptr)
      << "ISERDESE2 at issue_00655/top.v:11889";
  // issue_00655/top.v:11914: IDELAYE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IDELAYE2"), 11914, 1), nullptr)
      << "IDELAYE2 at issue_00655/top.v:11914";
  // issue_00655/top.v:11933: IOBUF IOBUF_15(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 11933, 1), nullptr)
      << "IOBUF at issue_00655/top.v:11933";
  // issue_00655/top.v:12222: (* ars_ff1 = "true", async_reg = "true" *) FDPE #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("FDPE"), 12222, 44), nullptr)
      << "FDPE at issue_00655/top.v:12222";
  // issue_00655/top.v:12232: (* ars_ff2 = "true", async_reg = "true" *) FDPE #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("FDPE"), 12232, 44), nullptr)
      << "FDPE at issue_00655/top.v:12232";
  // issue_00655/top.v:12242: (* ars_ff1 = "true", async_reg = "true" *) FDPE #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("FDPE"), 12242, 44), nullptr)
      << "FDPE at issue_00655/top.v:12242";
  // issue_00655/top.v:12252: (* ars_ff2 = "true", async_reg = "true" *) FDPE #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("FDPE"), 12252, 44), nullptr)
      << "FDPE at issue_00655/top.v:12252";
  // issue_00655/top.v:12262: (* ars_ff1 = "true", async_reg = "true" *) FDPE #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("FDPE"), 12262, 44), nullptr)
      << "FDPE at issue_00655/top.v:12262";
  // issue_00655/top.v:12272: (* ars_ff2 = "true", async_reg = "true" *) FDPE #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("FDPE"), 12272, 44), nullptr)
      << "FDPE at issue_00655/top.v:12272";
  // issue_00655/top.v:12282: (* ars_ff1 = "true", async_reg = "true" *) FDPE #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("FDPE"), 12282, 44), nullptr)
      << "FDPE at issue_00655/top.v:12282";
  // issue_00655/top.v:12292: (* ars_ff2 = "true", async_reg = "true" *) FDPE #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("FDPE"), 12292, 44), nullptr)
      << "FDPE at issue_00655/top.v:12292";
  // issue_00655/verilog/submodule/rtl/jtag_tap_spartan6.v:46: BSCAN_SPARTAN6 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BSCAN_SPARTAN6"), 46, 1), nullptr)
      << "BSCAN_SPARTAN6 at issue_00655/verilog/submodule/rtl/jtag_tap_spartan6.v:46";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
