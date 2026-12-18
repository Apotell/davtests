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
// Arguments: UnitAmiqEth.hlc
// Source: tests/UnitAmiqEth/amiq_eth_pkg.sv.ck0
//
// CmdIncludePathDoesNotExist: an include directory given on the command line does not exist.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UnitAmiqEthTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitAmiqEth.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UnitAmiqEthTest, ReportsCmdIncludePathDoesNotExist) {
  EXPECT_NE(findEvent(EventType::CmdIncludePathDoesNotExist), nullptr) << "on the command line";
}

TEST_F(UnitAmiqEthTest, ReportsCompUndefinedVariable) {
  // line 2213: foreach (client_data [index])
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("client_data"), 2213, 14), nullptr)
      << "client_data at line 2213";
  // line 2218: bit [$bits(client_data[0])-1:0] __vector = client_data[index];
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("client_data"), 2218, 49), nullptr)
      << "client_data at line 2218";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("client_data"), 2218, 17), nullptr)
      << "client_data at line 2218";
  // line 2219: { << int { __array }} = {{($bits(int) - ($bits(client_data[0]) % $bits(int))) {1'b0}}, __vector};
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("client_data"), 2219, 53), nullptr)
      << "client_data at line 2219";
  // line 2221: packer.pack_ints(__array, $bits(client_data[0]));
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("client_data"), 2221, 36), nullptr)
      << "client_data at line 2221";
  // line 2693: uvm_report_fatal ("AMIQ_ETH", $sformatf("Could not cast int %X to ether_type", int_ether_type),
  // UVM_NONE, "/home/alain/surelog_base/SVIncCompil/Testcases/AmiqEth/sv/amiq_eth_packet_jumbo.sv", 125, "", 1);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("int_ether_type"), 2693, 87), nullptr)
      << "int_ether_type at line 2693";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
