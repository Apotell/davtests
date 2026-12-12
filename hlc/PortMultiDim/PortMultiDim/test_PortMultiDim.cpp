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

// Tests for tests/PortMultiDim/dut.sv
//
//    1  module ibex_multdiv_fast (
//    2      input logic [33:0] imd_val_q_i[2]
//    3  );
//    5    logic [31:0] op_denominator_q;
//    6    assign op_denominator_q = imd_val_q_i[1][31:0];
//    8  endmodule
//
// What the standard (IEEE 1800-2023) requires:
//   - 7.4 / 7.4.2: imd_val_q_i is an unpacked array of 2 elements ([2] is [0:1]) of the packed
//     type logic [33:0].
//   - 23.2.2.3: an input with a data type and no net type is a net.
//   - 7.4.6 / 11.5.1: imd_val_q_i[1][31:0] first selects element 1 of the unpacked dimension, then
//     the part [31:0] of that element; both selects are constant.
//   - 6.8: op_denominator_q is a variable of type logic [31:0], driven by the continuous assignment.
//
// Checked (definition model, getAllModules()):
//   - CompilesWithoutErrors, PortIsInputNet, PortIsUnpackedArrayOfLogic33To0,
//     OpDenominatorQIsLogic31To0Variable, AssignSelectsElementThenPart.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class PortMultiDimTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PortMultiDim.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule() {
    return hldb::findByDefName<hldb::Module>("ibex_multdiv_fast", m_design->getAllModules());
  }

  static void expectConstRange(const hldb::Range *range, std::string_view left, std::string_view right) {
    ASSERT_NE(range, nullptr);
    const hldb::Constant *const l = any_cast<hldb::Constant>(range->getLeftExpr());
    const hldb::Constant *const r = any_cast<hldb::Constant>(range->getRightExpr());
    ASSERT_NE(l, nullptr);
    ASSERT_NE(r, nullptr);
    EXPECT_EQ(l->getDecompile(), left);
    EXPECT_EQ(r->getDecompile(), right);
  }

  static void expectLogicRange(const hldb::Typespec *ts, std::string_view left, std::string_view right) {
    const hldb::LogicTypespec *const logic = any_cast<hldb::LogicTypespec>(ts);
    ASSERT_NE(logic, nullptr);
    ASSERT_NE(logic->getRanges(), nullptr);
    ASSERT_EQ(logic->getRanges()->size(), 1u);
    expectConstRange(logic->getRanges()->at(0), left, right);
  }
};

TEST_F(PortMultiDimTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(PortMultiDimTest, PortIsInputNet) {
  const hldb::Module *const m = getModule();
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getPorts(), nullptr);
  ASSERT_EQ(m->getPorts()->size(), 1u);
  const hldb::Port *const p = m->getPorts()->at(0);
  EXPECT_EQ(p->getName(), std::string_view("imd_val_q_i"));
  EXPECT_EQ(p->getDirection(), vpiInput);
  const hldb::Any *const actual = hldb::getActual(p->getLowConn());
  ASSERT_NE(actual, nullptr);
  EXPECT_EQ(actual->getAnyType(), hldb::AnyType::Net) << "23.2.2.3: an input with a data type is a net";
}

TEST_F(PortMultiDimTest, PortIsUnpackedArrayOfLogic33To0) {
  const hldb::Module *const m = getModule();
  ASSERT_NE(m, nullptr);
  const hldb::Port *const p = hldb::findByName<hldb::Port>("imd_val_q_i", m->getPorts());
  ASSERT_NE(p, nullptr);
  const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(p);
  ASSERT_NE(array, nullptr) << "imd_val_q_i has the unpacked dimension [2]";
  EXPECT_FALSE(array->getPacked());
  EXPECT_EQ(array->getArrayType(), vpiStaticArray);
  expectLogicRange(hldb::getTypespec(array->getElemTypespec()), "33", "0");
}

TEST_F(PortMultiDimTest, OpDenominatorQIsLogic31To0Variable) {
  const hldb::Module *const m = getModule();
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("op_denominator_q", m->getVariables());
  ASSERT_NE(v, nullptr);
  expectLogicRange(hldb::getTypespec(v), "31", "0");
}

TEST_F(PortMultiDimTest, AssignSelectsElementThenPart) {
  const hldb::Module *const m = getModule();
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const ca = m->getContAssigns()->at(0);
  EXPECT_EQ(hldb::getActual(ca->getLhs()), hldb::findByName<hldb::Variable>("op_denominator_q", m->getVariables()));

  const hldb::PartSelect *const part = any_cast<hldb::PartSelect>(ca->getRhs());
  ASSERT_NE(part, nullptr) << "the outer select is the part [31:0]";
  EXPECT_TRUE(part->getConstantSelect());
  expectConstRange(part->getRange(), "31", "0");

  const hldb::BitSelect *const element = any_cast<hldb::BitSelect>(part->getPrefix());
  ASSERT_NE(element, nullptr) << "the part is taken from the element imd_val_q_i[1]";
  EXPECT_TRUE(element->getConstantSelect());
  const hldb::Constant *const index = any_cast<hldb::Constant>(element->getIndex());
  ASSERT_NE(index, nullptr);
  EXPECT_EQ(index->getDecompile(), std::string_view("1"));
  const hldb::Port *const p = hldb::findByName<hldb::Port>("imd_val_q_i", m->getPorts());
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(hldb::getActual(element->getPrefix()), hldb::getActual(p->getLowConn()))
      << "the element is selected from the port's net";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
