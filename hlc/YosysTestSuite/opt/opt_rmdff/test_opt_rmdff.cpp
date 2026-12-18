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
// Arguments: opt_rmdff.hlc
// Source: tests/YosysTestSuite/opt/opt_rmdff.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class OptRmdffTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "opt_rmdff.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(OptRmdffTest, ReportsUnsupportedTypespec) {
  // line 2: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove0 (.CLK(C), .D(D), .EN(1'b0), .Q(Q[0])); // EN
  // is never active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 2, 1), nullptr) << "$dffe at line 2";
  // line 4: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove1 (.CLK(C), .D(D), .EN(1'b0), .Q(Q1)); // EN
  // is never active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 4, 1), nullptr) << "$dffe at line 4";
  // line 5: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove2 (.CLK(C), .D(D), .EN(1'bx), .Q(Q[2])); // EN
  // is don't care
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 5, 1), nullptr) << "$dffe at line 5";
  // line 6: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) keep3 (.CLK(C), .D(D), .EN(1'b1), .Q(Q[3])); // EN
  // is always active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 6, 1), nullptr) << "$dffe at line 6";
  // line 8: \$dffe #(.WIDTH(1), .CLK_POLARITY(0), .EN_POLARITY(1)) keep4 (.CLK(C), .D(D), .EN(1'b1), .Q(Q4)); // EN is
  // always active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 8, 1), nullptr) << "$dffe at line 8";
  // line 9: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) remove5 (.CLK(C), .D(D), .EN(1'b1), .Q(Q[5])); // EN
  // is never active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 9, 1), nullptr) << "$dffe at line 9";
  // line 10: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) remove6 (.CLK(C), .D(D), .EN(1'bx), .Q(Q[6])); //
  // EN is don't care
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 10, 1), nullptr) << "$dffe at line 10";
  // line 12: \$dffe #(.WIDTH(1), .CLK_POLARITY(0), .EN_POLARITY(0)) keep7 (.CLK(C), .D(D), .EN(E), .Q(Q7)); // EN is
  // non constant
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 12, 1), nullptr) << "$dffe at line 12";
  // line 14: \$_DFFE_PP_ remove8 (.C(C), .D(D), .E(1'b0), .Q(Q[8])); // EN is never active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 14, 1), nullptr)
      << "$_DFFE_PP_ at line 14";
  // line 16: \$_DFFE_PP_ remove9 (.C(C), .D(D), .E(1'b0), .Q(Q9)); // EN is never active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 16, 1), nullptr)
      << "$_DFFE_PP_ at line 16";
  // line 17: \$_DFFE_PP_ remove10 (.C(C), .D(D), .E(1'bx), .Q(Q[10])); // EN is don't care
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 17, 1), nullptr)
      << "$_DFFE_PP_ at line 17";
  // line 18: \$_DFFE_PP_ keep11 (.C(C), .D(D), .E(1'b1), .Q(Q[11])); // EN is always active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 18, 1), nullptr)
      << "$_DFFE_PP_ at line 18";
  // line 20: \$_DFFE_PP_ keep12 (.C(C), .D(D), .E(1'b1), .Q(Q12)); // EN is always active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 20, 1), nullptr)
      << "$_DFFE_PP_ at line 20";
  // line 22: \$_DFFE_NN_ remove13 (.C(C), .D(D), .E(1'b1), .Q(Q[13])); // EN is never active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 22, 1), nullptr)
      << "$_DFFE_NN_ at line 22";
  // line 24: \$_DFFE_NN_ remove14 (.C(C), .D(D), .E(1'b1), .Q(Q14)); // EN is never active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 24, 1), nullptr)
      << "$_DFFE_NN_ at line 24";
  // line 25: \$_DFFE_NN_ remove15 (.C(C), .D(D), .E(1'bx), .Q(Q[15])); // EN is don't care
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 25, 1), nullptr)
      << "$_DFFE_NN_ at line 25";
  // line 26: \$_DFFE_NN_ keep16 (.C(C), .D(D), .E(1'b0), .Q(Q[16])); // EN is always active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 26, 1), nullptr)
      << "$_DFFE_NN_ at line 26";
  // line 28: \$_DFFE_NN_ keep17 (.C(C), .D(D), .E(1'b0), .Q(Q17)); // EN is always active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 28, 1), nullptr)
      << "$_DFFE_NN_ at line 28";
  // line 30: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove18 (.CLK(1'b0), .D(D), .EN(E), .Q(Q[18])); //
  // CLK is constant
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 30, 1), nullptr) << "$dffe at line 30";
  // line 32: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove19 (.CLK(1'b1), .D(D), .EN(E), .Q(Q19)); //
  // CLK is constant
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 32, 1), nullptr) << "$dffe at line 32";
  // line 33: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove20 (.CLK(C), .D(1'bx), .EN(E), .Q(Q[20])); //
  // D is undriven, Q has no initial value
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 33, 1), nullptr) << "$dffe at line 33";
  // line 35: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) keep21 (.CLK(C), .D(1'bx), .EN(E), .Q(Q21)); // D
  // is undriven, Q has initial value
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 35, 1), nullptr) << "$dffe at line 35";
  // line 39: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) noenable23 (.CLK(C), .D(1'b0), .EN(1'b1), .Q(Q23));
  // // D is constant, initial Q value same as D, EN is always active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 39, 1), nullptr) << "$dffe at line 39";
  // line 41: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) keep24 (.CLK(C), .D(1'b0), .EN(1'b0), .Q(Q24)); //
  // D is constant, initial Q value NOT same as D, EN is always active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 41, 1), nullptr) << "$dffe at line 41";
  // line 43: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) remove25 (.CLK(C), .D(1'b0), .EN(1'b1), .Q(Q25));
  // // D is constant, EN is never active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 43, 1), nullptr) << "$dffe at line 43";
  // line 44: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove26 (.CLK(C), .D(Q[26]), .EN(1'b1),
  // .Q(Q[26])); // D is Q, EN is always active
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 44, 1), nullptr) << "$dffe at line 44";
  // line 45: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) remove27 (.CLK(C), .D(Q[27]), .EN(1'b1),
  // .Q(Q[27])); // D is Q, EN is never active, but no initial value
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 45, 1), nullptr) << "$dffe at line 45";
  // line 46: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) remove28 (.CLK(C), .D(Q[28]), .EN(E), .Q(Q[28]));
  // // EN is nonconst, but no initial value
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 46, 1), nullptr) << "$dffe at line 46";
  // line 48: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) keep29 (.CLK(C), .D(Q[29]), .EN(1'b1), .Q(Q29)); //
  // EN is always active, but with initial value
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 48, 1), nullptr) << "$dffe at line 48";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
