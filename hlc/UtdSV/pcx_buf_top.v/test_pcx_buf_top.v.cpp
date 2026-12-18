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
// Arguments: pcx_buf_top.v.hlc
// Source: tests/UtdSV/pcx_buf_top.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PcxBufTopVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pcx_buf_top.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PcxBufTopVTest, ReportsUnsupportedTypespec) {
  // line 456: pcx_buf_pm pm3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pm"), 456, 4), nullptr)
      << "pcx_buf_pm at line 456";
  // line 472: pcx_buf_pm pm4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pm"), 472, 4), nullptr)
      << "pcx_buf_pm at line 472";
  // line 505: pcx_buf_pm_even pm3_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pm_even"), 505, 4), nullptr)
      << "pcx_buf_pm_even at line 505";
  // line 528: pcx_buf_pm_even pm4_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pm_even"), 528, 4), nullptr)
      << "pcx_buf_pm_even at line 528";
  // line 586: pcx_buf_pm_odd pm3_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pm_odd"), 586, 4), nullptr)
      << "pcx_buf_pm_odd at line 586";
  // line 619: pcx_buf_pm_odd pm4_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pm_odd"), 619, 4), nullptr)
      << "pcx_buf_pm_odd at line 619";
  // line 667: pcx_buf_pt pt0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pt"), 667, 4), nullptr)
      << "pcx_buf_pt at line 667";
  // line 695: pcx_buf_pt pt1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pt"), 695, 4), nullptr)
      << "pcx_buf_pt at line 695";
  // line 723: pcx_buf_pt pt2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pt"), 723, 4), nullptr)
      << "pcx_buf_pt at line 723";
  // line 751: pcx_buf_pt pt5(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pt"), 751, 4), nullptr)
      << "pcx_buf_pt at line 751";
  // line 779: pcx_buf_pt pt6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pt"), 779, 4), nullptr)
      << "pcx_buf_pt at line 779";
  // line 807: pcx_buf_pt pt7(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pt"), 807, 4), nullptr)
      << "pcx_buf_pt at line 807";
  // line 836: pcx_buf_pt1 pt3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pt1"), 836, 4), nullptr)
      << "pcx_buf_pt1 at line 836";
  // line 864: pcx_buf_pt1 pt4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pt1"), 864, 4), nullptr)
      << "pcx_buf_pt1 at line 864";
  // line 877: pcx_buf_p0 p0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_p0"), 877, 4), nullptr)
      << "pcx_buf_p0 at line 877";
  // line 916: pcx_buf_p0_even p0_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_p0_even"), 916, 3), nullptr)
      << "pcx_buf_p0_even at line 916";
  // line 975: pcx_buf_p0_odd p0_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_p0_odd"), 975, 4), nullptr)
      << "pcx_buf_p0_odd at line 975";
  // line 1010: pcx_buf_p1 p1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_p1"), 1010, 4), nullptr)
      << "pcx_buf_p1 at line 1010";
  // line 1101: pcx_buf_pdl pdl1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdl"), 1101, 4), nullptr)
      << "pcx_buf_pdl at line 1101";
  // line 1106: pcx_buf_pdl pdl2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdl"), 1106, 4), nullptr)
      << "pcx_buf_pdl at line 1106";
  // line 1136: pcx_buf_pdl_even pdl1_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdl_even"), 1136, 4), nullptr)
      << "pcx_buf_pdl_even at line 1136";
  // line 1159: pcx_buf_pdl_even pdl2_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdl_even"), 1159, 4), nullptr)
      << "pcx_buf_pdl_even at line 1159";
  // line 1218: pcx_buf_pdl_odd pdl1_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdl_odd"), 1218, 4), nullptr)
      << "pcx_buf_pdl_odd at line 1218";
  // line 1251: pcx_buf_pdl_odd pdl2_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdl_odd"), 1251, 4), nullptr)
      << "pcx_buf_pdl_odd at line 1251";
  // line 1284: pcx_buf_p3 p3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_p3"), 1284, 4), nullptr)
      << "pcx_buf_p3 at line 1284";
  // line 1365: pcx_buf_pdr pdr5(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdr"), 1365, 3), nullptr)
      << "pcx_buf_pdr at line 1365";
  // line 1370: pcx_buf_pdr pdr6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdr"), 1370, 3), nullptr)
      << "pcx_buf_pdr at line 1370";
  // line 1400: pcx_buf_pdr_even pdr5_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdr_even"), 1400, 3), nullptr)
      << "pcx_buf_pdr_even at line 1400";
  // line 1423: pcx_buf_pdr_even pdr6_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdr_even"), 1423, 3), nullptr)
      << "pcx_buf_pdr_even at line 1423";
  // line 1481: pcx_buf_pdr_odd pdr5_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdr_odd"), 1481, 4), nullptr)
      << "pcx_buf_pdr_odd at line 1481";
  // line 1514: pcx_buf_pdr_odd pdr6_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_pdr_odd"), 1514, 4), nullptr)
      << "pcx_buf_pdr_odd at line 1514";
  // line 1547: pcx_buf_p4 p4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_p4"), 1547, 4), nullptr)
      << "pcx_buf_p4 at line 1547";
  // line 1587: pcx_buf_p4_even p4_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_p4_even"), 1587, 3), nullptr)
      << "pcx_buf_p4_even at line 1587";
  // line 1645: pcx_buf_p4_odd p4_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_p4_odd"), 1645, 4), nullptr)
      << "pcx_buf_p4_odd at line 1645";
  // line 1690: pcx_buf_scache buf0_1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1690, 4), nullptr)
      << "pcx_buf_scache at line 1690";
  // line 1697: pcx_buf_scache buf1_1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1697, 4), nullptr)
      << "pcx_buf_scache at line 1697";
  // line 1704: pcx_buf_scache buf2_1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1704, 4), nullptr)
      << "pcx_buf_scache at line 1704";
  // line 1711: pcx_buf_scache buf3_1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1711, 4), nullptr)
      << "pcx_buf_scache at line 1711";
  // line 1727: pcx_buf_scache buf0_2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1727, 4), nullptr)
      << "pcx_buf_scache at line 1727";
  // line 1743: pcx_buf_scache buf1_2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1743, 4), nullptr)
      << "pcx_buf_scache at line 1743";
  // line 1759: pcx_buf_scache buf2_2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1759, 4), nullptr)
      << "pcx_buf_scache at line 1759";
  // line 1766: pcx_buf_scache buf3_2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1766, 4), nullptr)
      << "pcx_buf_scache at line 1766";
  // line 1783: pcx_buf_scache buf0_3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1783, 4), nullptr)
      << "pcx_buf_scache at line 1783";
  // line 1790: pcx_buf_scache buf1_3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1790, 4), nullptr)
      << "pcx_buf_scache at line 1790";
  // line 1797: pcx_buf_scache buf2_3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1797, 4), nullptr)
      << "pcx_buf_scache at line 1797";
  // line 1804: pcx_buf_scache buf3_3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1804, 4), nullptr)
      << "pcx_buf_scache at line 1804";
  // line 1821: pcx_buf_scache buf0_4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1821, 4), nullptr)
      << "pcx_buf_scache at line 1821";
  // line 1837: pcx_buf_scache buf1_4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1837, 4), nullptr)
      << "pcx_buf_scache at line 1837";
  // line 1853: pcx_buf_scache buf2_4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1853, 4), nullptr)
      << "pcx_buf_scache at line 1853";
  // line 1860: pcx_buf_scache buf3_4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_scache"), 1860, 4), nullptr)
      << "pcx_buf_scache at line 1860";
  // line 1882: pcx_data_px2 pcx_scache0_dat_px2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_data_px2"), 1882, 4), nullptr)
      << "pcx_data_px2 at line 1882";
  // line 1910: pcx_data_px2 pcx_scache1_dat_px2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_data_px2"), 1910, 4), nullptr)
      << "pcx_data_px2 at line 1910";
  // line 1938: pcx_data_px2 pcx_scache2_dat_px2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_data_px2"), 1938, 4), nullptr)
      << "pcx_data_px2 at line 1938";
  // line 1966: pcx_data_px2 pcx_scache3_dat_px2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_data_px2"), 1966, 4), nullptr)
      << "pcx_data_px2 at line 1966";
  // line 1988: pcx_buf_fpio buffpio(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_fpio"), 1988, 4), nullptr)
      << "pcx_buf_fpio at line 1988";
  // line 2009: pcx_data_px2 pcx_fpiodata_px2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_data_px2"), 2009, 4), nullptr)
      << "pcx_data_px2 at line 2009";
  // line 2033: pcx_buf_fpio buffpio_inff(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_fpio"), 2033, 3), nullptr)
      << "pcx_buf_fpio at line 2033";
  // line 2051: pcx_databuf_pa bufio_outff(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_databuf_pa"), 2051, 3), nullptr)
      << "pcx_databuf_pa at line 2051";
  // line 2072: pcx_data_px2 pcx_iodata_px2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_data_px2"), 2072, 4), nullptr)
      << "pcx_data_px2 at line 2072";
  // line 2096: pcx_databuf_pa bufio_inff(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_databuf_pa"), 2096, 3), nullptr)
      << "pcx_databuf_pa at line 2096";
  // line 2113: pcx_databuf_pa pcx_databuf_pa1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_databuf_pa"), 2113, 4), nullptr)
      << "pcx_databuf_pa at line 2113";
  // line 2120: pcx_databuf_pa pcx_databuf_pa3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_databuf_pa"), 2120, 4), nullptr)
      << "pcx_databuf_pa at line 2120";
  // line 2127: pcx_databuf_pa pcx_databuf_pa5(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_databuf_pa"), 2127, 4), nullptr)
      << "pcx_databuf_pa at line 2127";
  // line 2134: pcx_databuf_pa pcx_databuf_pa7(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_databuf_pa"), 2134, 4), nullptr)
      << "pcx_databuf_pa at line 2134";
  // line 2141: pcx_databuf_pa pcx_databuf_pa0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_databuf_pa"), 2141, 4), nullptr)
      << "pcx_databuf_pa at line 2141";
  // line 2148: pcx_databuf_pa pcx_databuf_pa2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_databuf_pa"), 2148, 4), nullptr)
      << "pcx_databuf_pa at line 2148";
  // line 2155: pcx_databuf_pa pcx_databuf_pa4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_databuf_pa"), 2155, 4), nullptr)
      << "pcx_databuf_pa at line 2155";
  // line 2162: pcx_databuf_pa pcx_databuf_pa6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_databuf_pa"), 2162, 4), nullptr)
      << "pcx_databuf_pa at line 2162";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
