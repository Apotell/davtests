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

// Tests for tests/PortDefaultValue/dut.sv (the code after line 8 is commented out)
//
//    2  module top();
//    3  bus_conn u1();
//    4  endmodule
//    6  module bus_conn (
//    7  input [7:0] datain = 8'hFF);
//    8  endmodule
//
// What the standard (IEEE 1800-2023) requires:
//   - 23.2.2.4: a singular input port may have a default value, a constant expression that is used
//     when the port is left unconnected in an instance. The file is legal.
//   - 23.2.2.3: datain has no data type and no net type, so it is a net of the default net type
//     (wire) with the implicit type logic [7:0].
//   - 23.3.2: u1 is an instance of bus_conn that connects nothing to datain.
//
// The definition model must hold everything an elaborator needs to apply the default later: the
// default value on the port's object, and the fact that u1 leaves datain unconnected.
//
// Checked (definition model, getAllModules()):
//   - CompilesWithoutErrors, DatainIsInputWireOf8Bits, DatainKeepsItsDefaultValue,
//     U1IsAnInstanceOfBusConn, U1LeavesDatainUnconnected.
// Checked only in an elaborated design (m_design->getElaborated()):
//   - inside U1LeavesDatainUnconnected: u1.datain takes the default 8'hFF.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class PortDefaultValueTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PortDefaultValue.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::RefInstance *getU1() {
    const hldb::Module *const top = getModule("top");
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>("u1", top->getRefInstances());
  }
};

TEST_F(PortDefaultValueTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(PortDefaultValueTest, DatainIsInputWireOf8Bits) {
  const hldb::Module *const m = getModule("bus_conn");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getPorts(), nullptr);
  ASSERT_EQ(m->getPorts()->size(), 1u);
  const hldb::Port *const p = m->getPorts()->at(0);
  EXPECT_EQ(p->getName(), std::string_view("datain"));
  EXPECT_EQ(p->getDirection(), vpiInput);
  const hldb::Net *const net = hldb::getActual<hldb::Net>(p->getLowConn());
  ASSERT_NE(net, nullptr) << "23.2.2.3: datain is a net";
  EXPECT_EQ(net->getNetType(), vpiWire);
  const hldb::LogicTypespec *const ts = hldb::getTypespec<hldb::LogicTypespec>(net);
  ASSERT_NE(ts, nullptr);
  ASSERT_NE(ts->getRanges(), nullptr);
  ASSERT_EQ(ts->getRanges()->size(), 1u);
  const hldb::Constant *const l = any_cast<hldb::Constant>(ts->getRanges()->at(0)->getLeftExpr());
  const hldb::Constant *const r = any_cast<hldb::Constant>(ts->getRanges()->at(0)->getRightExpr());
  ASSERT_NE(l, nullptr);
  ASSERT_NE(r, nullptr);
  EXPECT_EQ(l->getDecompile(), std::string_view("7"));
  EXPECT_EQ(r->getDecompile(), std::string_view("0"));
}

// 23.2.2.4: the default value 8'hFF belongs to the port declaration and must be kept by the model.
TEST_F(PortDefaultValueTest, DatainKeepsItsDefaultValue) {
  const hldb::Module *const m = getModule("bus_conn");
  ASSERT_NE(m, nullptr);
  const hldb::Net *const net = hldb::findByName<hldb::Net>("datain", m->getNets());
  ASSERT_NE(net, nullptr);
  const hldb::Constant *const def = any_cast<hldb::Constant>(net->getValue());
  ASSERT_NE(def, nullptr) << "the default value of datain is missing";
  EXPECT_EQ(def->getDecompile(), std::string_view("8'hFF"));
  EXPECT_EQ(def->getConstType(), vpiHexConst);
  EXPECT_EQ(def->getSize(), 8);
}

TEST_F(PortDefaultValueTest, U1IsAnInstanceOfBusConn) {
  const hldb::RefInstance *const u1 = getU1();
  ASSERT_NE(u1, nullptr);
  const hldb::ModuleTypespec *const ts = hldb::getActual<hldb::ModuleTypespec>(u1);
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getModule(), getModule("bus_conn"));
}

// u1() connects nothing: if the model keeps an (empty) connection for datain, it has no expression.
TEST_F(PortDefaultValueTest, U1LeavesDatainUnconnected) {
  const hldb::RefInstance *const u1 = getU1();
  ASSERT_NE(u1, nullptr);
  if (u1->getArguments() != nullptr) {
    for (const hldb::NamedArgument *const arg : *u1->getArguments()) {
      EXPECT_EQ(arg->getHighConn(), nullptr) << "u1() connects no expression";
    }
  }
  if (m_design->getElaborated()) {
    const hldb::Module *const m = getModule("bus_conn");
    ASSERT_NE(m, nullptr);
    const hldb::Net *const net = hldb::findByName<hldb::Net>("datain", m->getNets());
    ASSERT_NE(net, nullptr);
    const hldb::Constant *const def = any_cast<hldb::Constant>(net->getValue());
    ASSERT_NE(def, nullptr) << "23.2.2.4: the unconnected datain of u1 takes its default";
    EXPECT_EQ(def->getDecompile(), std::string_view("8'hFF"));
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
