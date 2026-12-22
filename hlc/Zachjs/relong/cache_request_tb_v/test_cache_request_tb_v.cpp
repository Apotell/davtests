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

// An instance of an undefined module, connected by name (IEEE 1800-2023 Sec 23.3.2):
//
//   `default_nettype none
//   module top;
//     wire [5:0] index; wire [3:0] offset; wire [103:0] flatRequest; reg [10:0] dataIn;
//     CacheHelper dut(.index(index), .offset(offset), .flatRequest(flatRequest));   // line 10
//     assign {index, offset} = dataIn[9:0];                                         // line 16
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for CacheHelper at line 10.
//
// Source: tests/Zachjs/relong/cache_request_tb.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class CacheRequestTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cache_request_tb_v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
  // The net 'name' of 'module': a wire of 'width' bits.
  static void expectWire(const hldb::Module *module, std::string_view name, uint64_t width) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(name, module->getNets());
    ASSERT_NE(net, nullptr) << "net '" << name << "' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << name;
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), width) << name;
  }
  // The variable 'name' of 'module', 'width' bits wide.
  static void expectVariable(const hldb::Module *module, std::string_view name, uint64_t width) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '" << name << "' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), width) << name;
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

TEST_F(CacheRequestTbVTest, ReportsUnsupportedTypespec) {
  // line 10: CacheHelper dut(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("CacheHelper"), 10, 5), nullptr)
      << "CacheHelper at line 10";
}

TEST_F(CacheRequestTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  expectWire(top, "index", 6);
  expectWire(top, "offset", 4);
  expectWire(top, "flatRequest", 104);
  expectVariable(top, "dataIn", 11);
}

TEST_F(CacheRequestTbVTest, InstanceDut) {
  // lines 10-14
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("dut", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'dut' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'dut' does not resolve";
  EXPECT_EQ(type->getName(), std::string_view("CacheHelper"));
  ASSERT_NE(instance->getArguments(), nullptr);
  EXPECT_EQ(instance->getArguments()->size(), 3u);
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "index");
    ASSERT_NE(argument, nullptr) << ".index not connected";
    EXPECT_TRUE(argument->getConnByName()) << "index";
    EXPECT_NE(hldb::getActual<hldb::Net>(argument->getHighConn()), nullptr) << ".index(index)";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), hldb::findByName<hldb::Net>("index", top->getNets()))
        << ".index(index)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "offset");
    ASSERT_NE(argument, nullptr) << ".offset not connected";
    EXPECT_TRUE(argument->getConnByName()) << "offset";
    EXPECT_NE(hldb::getActual<hldb::Net>(argument->getHighConn()), nullptr) << ".offset(offset)";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()),
              hldb::findByName<hldb::Net>("offset", top->getNets()))
        << ".offset(offset)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "flatRequest");
    ASSERT_NE(argument, nullptr) << ".flatRequest not connected";
    EXPECT_TRUE(argument->getConnByName()) << "flatRequest";
    EXPECT_NE(hldb::getActual<hldb::Net>(argument->getHighConn()), nullptr) << ".flatRequest(flatRequest)";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()),
              hldb::findByName<hldb::Net>("flatRequest", top->getNets()))
        << ".flatRequest(flatRequest)";
  }
}

TEST_F(CacheRequestTbVTest, ConcatenationAssignment) {
  // line 16: assign {index, offset} = dataIn[9:0];
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);
  ASSERT_EQ(top->getContAssigns()->size(), 1u);
  const hldb::Operation *const lhs = any_cast<hldb::Operation>(top->getContAssigns()->at(0)->getLhs());
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getOpType(), vpiConcatOp);
  ASSERT_NE(lhs->getOperands(), nullptr);
  ASSERT_EQ(lhs->getOperands()->size(), 2u);
  EXPECT_NE(hldb::getActual<hldb::Net>(lhs->getOperands()->at(0)), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(lhs->getOperands()->at(0)),
            hldb::findByName<hldb::Net>("index", top->getNets()));
  EXPECT_NE(hldb::getActual<hldb::Net>(lhs->getOperands()->at(1)), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(lhs->getOperands()->at(1)),
            hldb::findByName<hldb::Net>("offset", top->getNets()));
  EXPECT_EQ(top->getContAssigns()->at(0)->getRhs()->getAnyType(), hldb::AnyType::PartSelect);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
