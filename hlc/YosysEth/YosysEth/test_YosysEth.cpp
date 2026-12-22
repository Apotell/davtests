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

// A wrapper of a UDP stack (IEEE 1800-2023 Sec 22.4, Sec 23.3.2):
//
//   module udp_complete_64_top #(...) (...);
//     udp_complete_64 #(...) top (...);   // line 170
//   endmodule
//   `include "verilog-ethernet/rtl/udp_complete_64.v"   // lines 317-335: 19 includes
//   ...
//
// The included files are not part of the test suite:
// - PpCannotOpenIncludeFile for each of the 19 files.
// So udp_complete_64 is not defined. An instance shall name a module, interface, program or checker that is defined
// (Sec 23.3.2).
// - UnsupportedTypespec for udp_complete_64 at line 170.
//
// Source: tests/YosysEth/udp_complete_64_top.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysEthTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysEth.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(YosysEthTest, ReportsPpCannotOpenIncludeFile) {
  // lines 317-335: `include "verilog-ethernet/..."
  struct Expected {
    std::string_view m_file;
    uint32_t m_line;
  };
  const Expected expected[] = {
      {"verilog-ethernet/rtl/udp_complete_64.v", 317},
      {"verilog-ethernet/rtl/udp_64.v", 318},
      {"verilog-ethernet/rtl/ip_complete_64.v", 319},
      {"verilog-ethernet/rtl/ip_arb_mux.v", 320},
      {"verilog-ethernet/rtl/../lib/axis/rtl/arbiter.v", 321},
      {"verilog-ethernet/rtl/arp_64.v", 322},
      {"verilog-ethernet/rtl/ip_64.v", 323},
      {"verilog-ethernet/rtl/eth_arb_mux.v", 324},
      {"verilog-ethernet/rtl/udp_checksum_gen_64.v", 325},
      {"verilog-ethernet/rtl/udp_ip_tx_64.v", 326},
      {"verilog-ethernet/rtl/udp_ip_rx_64.v", 327},
      {"verilog-ethernet/lib/axis/rtl/axis_fifo.v", 328},
      {"verilog-ethernet/rtl/ip_eth_tx_64.v", 329},
      {"verilog-ethernet/rtl/ip_eth_rx_64.v", 330},
      {"verilog-ethernet/rtl/arp_cache.v", 331},
      {"verilog-ethernet/rtl/arp_eth_tx_64.v", 332},
      {"verilog-ethernet/rtl/arp_eth_rx_64.v", 333},
      {"verilog-ethernet/lib/axis/rtl/priority_encoder.v", 334},
      {"verilog-ethernet/rtl/lfsr.v", 335},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, e.m_file, e.m_line, 1), nullptr) << e.m_file;
  }
}

TEST_F(YosysEthTest, ReportsUnsupportedTypespec) {
  // line 170: udp_complete_64 #(...) top (...);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("udp_complete_64"), 170, 1), nullptr)
      << "udp_complete_64 at line 170";
}

TEST_F(YosysEthTest, WrapperInstance) {
  // line 170: the instance top of the undefined module udp_complete_64.
  const hldb::Module *const module = getModule("udp_complete_64_top");
  ASSERT_NE(module, nullptr) << "module 'udp_complete_64_top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("top", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'top' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr);
  EXPECT_EQ(type->getName(), std::string_view("udp_complete_64"));
  EXPECT_TRUE(isTopLevel(module));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
