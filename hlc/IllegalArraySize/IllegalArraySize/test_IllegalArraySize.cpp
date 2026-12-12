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

// Tests for tests/IllegalArraySize/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// 7.4.2: an unpacked dimension written as [size] is "a single positive constant integer
// expression" giving the number of elements; [size] means [0:size-1]. A size of 0 or less is not
// positive, so it is an error, whether written as a literal or through a constant whose value is
// known without an instance (a local parameter, 6.20.4).
//
// Checked:
//   - ERR line 3:  'reg illegal[0];'    a size of 0
//   - ERR line 9:  'logic b[-1];'       a negative size
//   - ERR line 14: 'logic c[N];'        a size of 0 through 'localparam int N = 0;'
//   - Each variable is still declared, the legal 'logic d[1];' included
// Not checked:
//   - The diagnostic code is HLC's choice; both codes describe the rule.
//   - A size given by an overridable parameter: its value depends on the instance (23.10).
//
// Source under test (line numbers match the .sv file):
//   1  module test();
//   3  reg illegal[0];
//   5  endmodule // test
//   8  module negative_size();
//   9    logic b[-1];
//  10  endmodule
//  12  module localparam_size();
//  13    localparam int N = 0;
//  14    logic c[N];
//  15  endmodule
//  17  module legal_size();
//  18    logic d[1];
//  19  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/variable.h>

#include <cstdint>
#include <initializer_list>
#include <string_view>

namespace hlc {

class IllegalArraySizeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "IllegalArraySize.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Variable *getVar(std::string_view module, std::string_view name) {
    const hldb::Module *const m = hldb::findByDefName<hldb::Module>(module, m_design->getAllModules());
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, m->getVariables());
  }

  // True when an event of one of 'codes' is reported on 'line'.
  bool anyEvent(std::initializer_list<uint32_t> codes, uint32_t line) {
    for (const uint32_t code : codes) {
      if (!findEvents(code, line).empty()) return true;
    }
    return false;
  }
};

// reg illegal[0];
TEST_F(IllegalArraySizeTest, ZeroSizeIsRejected) {
  EXPECT_TRUE(anyEvent({EventType::ElabIllegalZeroValue, EventType::CompIllegalRange}, 3))
      << "line 3: an unpacked dimension [0] has no elements";
}

// logic b[-1];
TEST_F(IllegalArraySizeTest, NegativeSizeIsRejected) {
  EXPECT_TRUE(anyEvent({EventType::ElabIllegalZeroValue, EventType::CompIllegalRange}, 9))
      << "line 9: an unpacked dimension [-1] has no elements";
}

// localparam int N = 0; logic c[N];
TEST_F(IllegalArraySizeTest, ZeroSizeThroughLocalParameterIsRejected) {
  EXPECT_TRUE(anyEvent({EventType::ElabIllegalZeroValue, EventType::CompIllegalRange}, 14))
      << "line 14: N is 0, so [N] has no elements";
}

TEST_F(IllegalArraySizeTest, VariablesDeclared) {
  EXPECT_NE(getVar("test", "illegal"), nullptr);
  EXPECT_NE(getVar("negative_size", "b"), nullptr);
  EXPECT_NE(getVar("localparam_size", "c"), nullptr);
  EXPECT_NE(getVar("legal_size", "d"), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
