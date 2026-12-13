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

// Tests for tests/DefparamIllegalTarget/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (definitions as written, RefInstance for instances, no elaboration).
//
// What to check: which parameters a defparam may override.
// Checked:
//   - 'defparam s.W = 3;' (line 8) overrides the parameter W of sub, which is legal (23.10.1); its lhs
//     names W, declared in sub
//   - 'defparam s.L = 2;' (line 9): L is a local parameter, which "cannot directly be modified by
//     defparam statements" (6.20.4), so this is an error
//   - 'defparam s.T = my_t;' (line 10): "It shall be illegal to override a type parameter with a
//     defparam statement" (6.20.3)
//   - 'defparam s.TL = my_t;' (line 11): TL is a local type parameter, which no defparam may override
//     (6.20.3, 6.20.4)
// Not checked:
//   - The values the instance s takes: that needs elaboration
//
// Source under test (line numbers match the .sv file):
//    1  module sub #(parameter int W = 8, type T = int);
//    2    localparam int L = 4;
//    3    localparam type TL = int;
//    4  endmodule
//    5  typedef logic my_t;
//    6  module top;
//    7    sub s();
//    8    defparam s.W = 3;
//    9    defparam s.L = 2;
//   10    defparam s.T = my_t;
//   11    defparam s.TL = my_t;
//   12  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/def_param.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/type_parameter.h>

#include <cstdint>
#include <string_view>

namespace hlc {

class DefparamIllegalTargetTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "DefparamIllegalTarget.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The defparam of module top written on the given source line.
  static const hldb::DefParam *getDefParam(uint32_t line) {
    const hldb::Module *const top = getModule("top");
    if ((top == nullptr) || (top->getDefParams() == nullptr)) return nullptr;
    for (const hldb::DefParam *const dp : *top->getDefParams()) {
      if (dp->getStartLine() == line) return dp;
    }
    return nullptr;
  }

  // The parameter of module sub named 'name', a Parameter or a TypeParameter.
  static const hldb::Any *getSubParameter(std::string_view name) {
    const hldb::Module *const sub = getModule("sub");
    if (sub == nullptr) return nullptr;
    return hldb::findByName<hldb::Any>(name, sub->getParameters());
  }
};

// 23.10.1: a defparam overrides a parameter of another instance; s.W names W of sub.
TEST_F(DefparamIllegalTargetTest, ValueParameterTarget) {
  const hldb::DefParam *const dp = getDefParam(8);
  ASSERT_NE(dp, nullptr) << "defparam s.W";
  const hldb::Any *const w = getSubParameter("W");
  ASSERT_NE(w, nullptr) << "parameter W of sub";
  ASSERT_NE(dp->getLhs(), nullptr);
  EXPECT_EQ(dp->getLhs()->getAnyType(), hldb::AnyType::RefObj);
  EXPECT_EQ(hldb::getActual(dp->getLhs()), w) << "s.W names the parameter W of sub";
}

// 6.20.4: a local parameter cannot be modified by a defparam.
TEST_F(DefparamIllegalTargetTest, LocalParameterTargetIsError) {
  const hldb::DefParam *const dp = getDefParam(9);
  ASSERT_NE(dp, nullptr) << "defparam s.L";
  const hldb::Parameter *const l = hldb::getActual<hldb::Parameter>(dp->getLhs());
  ASSERT_NE(l, nullptr) << "s.L names the parameter L of sub";
  EXPECT_TRUE(l->getLocalParam());
  EXPECT_NE(findEvent(EventType::CannotOverrideLocalParameter, "L", 9, 12), nullptr)
      << "6.20.4: the local parameter L cannot be overridden by a defparam";
}

// 6.20.3: a type parameter cannot be overridden by a defparam.
TEST_F(DefparamIllegalTargetTest, TypeParameterTargetIsError) {
  const hldb::DefParam *const dp = getDefParam(10);
  ASSERT_NE(dp, nullptr) << "defparam s.T";
  const hldb::Any *const t = getSubParameter("T");
  ASSERT_NE(t, nullptr) << "type parameter T of sub";
  EXPECT_EQ(t->getAnyType(), hldb::AnyType::TypeParameter);
  ASSERT_NE(dp->getLhs(), nullptr);
  EXPECT_EQ(dp->getLhs()->getAnyType(), hldb::AnyType::RefTypespec) << "s.T names a type";
  EXPECT_EQ(hldb::getActual(dp->getLhs()), t) << "s.T names the type parameter T of sub";
  EXPECT_NE(findEvent(EventType::CannotDefparamTypeParameter, "T", 10, 12), nullptr)
      << "6.20.3: the type parameter T cannot be overridden by a defparam";
}

// 6.20.3: no type parameter, local or not, can be overridden by a defparam.
TEST_F(DefparamIllegalTargetTest, LocalTypeParameterTargetIsError) {
  const hldb::DefParam *const dp = getDefParam(11);
  ASSERT_NE(dp, nullptr) << "defparam s.TL";
  const hldb::TypeParameter *const tl = hldb::getActual<hldb::TypeParameter>(dp->getLhs());
  ASSERT_NE(tl, nullptr) << "s.TL names the type parameter TL of sub";
  EXPECT_TRUE(tl->getLocalParam());
  EXPECT_NE(findEvent(EventType::CannotDefparamTypeParameter, "TL", 11, 12), nullptr)
      << "6.20.3: the type parameter TL cannot be overridden by a defparam";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
