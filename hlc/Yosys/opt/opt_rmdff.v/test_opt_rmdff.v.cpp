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

// Instances of undefined cells named by escaped identifiers (IEEE 1800-2023 Sec 23.3.2, Sec 5.6.1):
//
//   module opt_rmdff_test (input C, input D, input E, output [29:0] Q);
//   \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove0 (.CLK(C), .D(D), .EN(1'b0), .Q(Q[0]));  // line 2
//   (* init = "1'b1" *) wire Q1; assign Q[1] = Q1;                                                        // line 3
//   ... \$dffe, \$_DFFE_PP_ and \$_DFFE_NN_ instances, lines 2-48
//
// The name of an escaped identifier leaves out the backslash and the terminating white space
// (Sec 5.6.1), so the cells are named $dffe, $_DFFE_PP_ and $_DFFE_NN_.
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for each of the 29 instances.
//
// Source: tests/Yosys/opt/opt_rmdff.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/attribute.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/param_assign.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/typespec.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysOptRmdffVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "opt_rmdff.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("opt_rmdff_test", m_design->getAllModules());
  }
  // The connection of instance 'instance' to the port named 'formal' (a connection by name).
  static const hldb::NamedArgument *getArgument(const hldb::RefInstance *instance, std::string_view formal) {
    if (instance->getArguments() == nullptr) return nullptr;
    for (const hldb::NamedArgument *const argument : *instance->getArguments()) {
      const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
      if ((low != nullptr) && (low->getName() == formal)) return argument;
    }
    return nullptr;
  }
};

TEST_F(YosysOptRmdffVTest, ReportsUnsupportedTypespec) {
  // One for each instance of an undefined cell.
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 2, 1), nullptr) << "$dffe at line 2";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 4, 1), nullptr) << "$dffe at line 4";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 5, 1), nullptr) << "$dffe at line 5";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 6, 1), nullptr) << "$dffe at line 6";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 8, 1), nullptr) << "$dffe at line 8";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 9, 1), nullptr) << "$dffe at line 9";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 10, 1), nullptr) << "$dffe at line 10";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 12, 1), nullptr) << "$dffe at line 12";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 14, 1), nullptr)
      << "$_DFFE_PP_ at line 14";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 16, 1), nullptr)
      << "$_DFFE_PP_ at line 16";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 17, 1), nullptr)
      << "$_DFFE_PP_ at line 17";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 18, 1), nullptr)
      << "$_DFFE_PP_ at line 18";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 20, 1), nullptr)
      << "$_DFFE_PP_ at line 20";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 22, 1), nullptr)
      << "$_DFFE_NN_ at line 22";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 24, 1), nullptr)
      << "$_DFFE_NN_ at line 24";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 25, 1), nullptr)
      << "$_DFFE_NN_ at line 25";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 26, 1), nullptr)
      << "$_DFFE_NN_ at line 26";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 28, 1), nullptr)
      << "$_DFFE_NN_ at line 28";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 30, 1), nullptr) << "$dffe at line 30";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 32, 1), nullptr) << "$dffe at line 32";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 33, 1), nullptr) << "$dffe at line 33";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 35, 1), nullptr) << "$dffe at line 35";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 39, 1), nullptr) << "$dffe at line 39";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 41, 1), nullptr) << "$dffe at line 41";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 43, 1), nullptr) << "$dffe at line 43";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 44, 1), nullptr) << "$dffe at line 44";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 45, 1), nullptr) << "$dffe at line 45";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 46, 1), nullptr) << "$dffe at line 46";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 48, 1), nullptr) << "$dffe at line 48";
}

TEST_F(YosysOptRmdffVTest, InstancesNameTheirCells) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'opt_rmdff_test' not found";
  const struct {
    std::string_view m_name;
    std::string_view m_cell;
  } expected[] = {
      {"remove0", "$dffe"},      {"remove1", "$dffe"},       {"remove2", "$dffe"},       {"keep3", "$dffe"},
      {"keep4", "$dffe"},        {"remove5", "$dffe"},       {"remove6", "$dffe"},       {"keep7", "$dffe"},
      {"remove8", "$_DFFE_PP_"}, {"remove9", "$_DFFE_PP_"},  {"remove10", "$_DFFE_PP_"}, {"keep11", "$_DFFE_PP_"},
      {"keep12", "$_DFFE_PP_"},  {"remove13", "$_DFFE_NN_"}, {"remove14", "$_DFFE_NN_"}, {"remove15", "$_DFFE_NN_"},
      {"keep16", "$_DFFE_NN_"},  {"keep17", "$_DFFE_NN_"},   {"remove18", "$dffe"},      {"remove19", "$dffe"},
      {"remove20", "$dffe"},     {"keep21", "$dffe"},        {"noenable23", "$dffe"},    {"keep24", "$dffe"},
      {"remove25", "$dffe"},     {"remove26", "$dffe"},      {"remove27", "$dffe"},      {"remove28", "$dffe"},
      {"keep29", "$dffe"}};
  for (const auto &e : expected) {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>(e.m_name, module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance '" << e.m_name << "' not found";
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << e.m_name;
    EXPECT_EQ(type->getName(), e.m_cell) << e.m_name;
  }
}

TEST_F(YosysOptRmdffVTest, ParameterOverridesOfRemove0) {
  // line 2: \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove0 (...);
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("remove0", module->getRefInstances());
  ASSERT_NE(instance, nullptr);
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr);
  ASSERT_NE(type->getParamAssigns(), nullptr);
  ASSERT_EQ(type->getParamAssigns()->size(), 3u);
  const std::string_view names[] = {"WIDTH", "CLK_POLARITY", "EN_POLARITY"};
  for (size_t i = 0; i < 3; ++i) {
    // Ordered as written.
    const hldb::ParamAssign *const assign = type->getParamAssigns()->at(i);
    EXPECT_TRUE(assign->getConnByName());
    const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
    ASSERT_NE(lhs, nullptr) << names[i];
    EXPECT_EQ(lhs->getName(), names[i]);
    const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
    ASSERT_NE(rhs, nullptr) << names[i];
    EXPECT_EQ(rhs->getDecompile(), std::string_view("1")) << names[i];
  }
}

TEST_F(YosysOptRmdffVTest, InitAttributesOnWires) {
  // (* init = "1'b1" *) wire Q1;  line 3: the attribute belongs to the declaration (Sec 5.12).
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr);
  for (const std::pair<std::string_view, std::string_view> &expected :
       {std::pair<std::string_view, std::string_view>{"Q1", "\"1'b1\""}, {"Q4", "\"1'b0\""}, {"Q29", "\"1'b1\""}}) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(expected.first, module->getNets());
    ASSERT_NE(net, nullptr) << "net '" << expected.first << "' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << expected.first;
    const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>("init", net->getAttributes());
    ASSERT_NE(attribute, nullptr) << expected.first << " has no attribute 'init'";
    const hldb::Constant *const value = attribute->getValue<hldb::Constant>();
    ASSERT_NE(value, nullptr) << expected.first;
    EXPECT_EQ(value->getDecompile(), expected.second) << expected.first;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
