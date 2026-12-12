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

// Tests for tests/Google/chapter-28/28.3--primitive_instance_array.sv
// Expected results follow IEEE 1800-2023 (28.3.6 arrays of instances, 37.11 instance arrays,
// 6.10 implicit declarations); they are not taken from any HLC log.
//
// Checked:
//   - CHK1-CHK3: the gate, switch and UDP arrays each have a vpiExpr that is a vpiListOp operation
//     (37.11 detail 1), owned by the array, whose operands are the connections in source order, each a
//     reference to the net written there
//   - The array's prototype primitive keeps its own terminals with the same connections
//   - CHK4: the list holds the connections as written: a part-select, a concatenation and a constant,
//     not the per-instance selects that 28.3.6 derives from them
//   - CHK5: an implicit net at a terminal (6.10) is listed by name
//   - No errors: the whole file is legal
// Not checked:
//   - Which bits each single instance receives: the definition model has no per-instance objects
//
// Source under test (line numbers match the .sv file):
//  17  // IEEE 1800-2023 Sec 28.3.6: arrays of gate, switch and UDP instances. Sec 37.11 detail 1: the vpiExpr
//  18  // of an instance array is a vpiListOp operation over the array's connections as written in the source.
//  19
//  20  // Checks in this file:
//  21  //   CHK1: gate array
//  22  //   CHK2: switch array
//  23  //   CHK3: UDP array
//  24  //   CHK4: connections that are a part-select, a concatenation and a constant
//  25  //   CHK5: an implicit net as a terminal connection (Sec 6.10)
//  26
//  27  primitive udp_and(output y, input a, input b);
//  28    table
//  29      0 ? : 0;
//  30      ? 0 : 0;
//  31      1 1 : 1;
//  32    endtable
//  33  endprimitive
//  34
//  35  module top;
//  36    wire [3:0] g_out, g_a, g_b;
//  37    wire [3:0] s_out, s_in;
//  38    wire s_en;
//  39    wire [3:0] u_out, u_a, u_b;
//  40    wire [1:0] c_out;
//  41    wire [3:0] i_out;
//  42    // CHK1
//  43    nand g_arr [3:0] (g_out, g_a, g_b);
//  44    // CHK2
//  45    nmos s_arr [3:0] (s_out, s_in, s_en);
//  46    // CHK3
//  47    udp_and u_arr [3:0] (u_out, u_a, u_b);
//  48    // CHK4
//  49    and c_arr [1:0] (c_out[1:0], {g_a[0], g_b[0]}, 1'b1);
//  50    // CHK5
//  51    buf i_arr [3:0] (i_out, imp);
//  52  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gate.h>
#include <hldb/gate_array.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/part_select.h>
#include <hldb/prim_term.h>
#include <hldb/primitive.h>
#include <hldb/primitive_array.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/switch_array.h>
#include <hldb/switch_tran.h>
#include <hldb/udp_array.h>
#include <hldb/udp_defn.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class PrimitiveInstanceArrayTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3--primitive_instance_array.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::PrimitiveArray *getArray(std::string_view name) {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::PrimitiveArray>(name, top->getPrimitiveArrays());
  }

  // IEEE 1800-2023 Sec 37.11 detail 1: the array's vpiExpr is a vpiListOp operation.
  static const hldb::Operation *getListOp(const hldb::PrimitiveArray *array) {
    if (array == nullptr) return nullptr;
    const hldb::Operation *const op = any_cast<hldb::Operation>(array->getExpr());
    if ((op == nullptr) || (op->getOpType() != vpiListOp)) return nullptr;
    return op;
  }

  // The list of 'array' holds one reference per name in 'names', in order, each bound to the net of that name
  // declared in top.
  static void expectNetOperands(std::string_view arrayName, const std::vector<std::string_view> &names) {
    const hldb::PrimitiveArray *const array = getArray(arrayName);
    ASSERT_NE(array, nullptr) << arrayName;
    ASSERT_NE(array->getExpr(), nullptr) << arrayName << " has no vpiExpr";
    const hldb::Operation *const op = getListOp(array);
    ASSERT_NE(op, nullptr) << arrayName << ": vpiExpr must be an Operation with vpiOpType vpiListOp";
    EXPECT_EQ(op->getParent(), array) << arrayName;
    ASSERT_NE(op->getOperands(), nullptr) << arrayName;
    ASSERT_EQ(op->getOperands()->size(), names.size()) << arrayName;
    for (size_t i = 0; i < names.size(); ++i) {
      const hldb::RefObj *const ref = any_cast<hldb::RefObj>(op->getOperands()->at(i));
      ASSERT_NE(ref, nullptr) << arrayName << " operand " << i;
      EXPECT_EQ(ref->getName(), names[i]) << arrayName << " operand " << i;
      EXPECT_EQ(ref->getParent(), op) << arrayName << " operand " << i;
      const hldb::Net *const net = hldb::findByName<hldb::Net>(names[i], hldb::getNets(getTop()));
      ASSERT_NE(net, nullptr) << names[i];
      EXPECT_EQ(ref->getActual(), net) << arrayName << " operand " << i;
    }
  }
};

// CHK1: nand g_arr [3:0] (g_out, g_a, g_b);
TEST_F(PrimitiveInstanceArrayTest, GateArrayListsItsConnections) {
  const hldb::GateArray *const array = any_cast<hldb::GateArray>(getArray("g_arr"));
  ASSERT_NE(array, nullptr) << "g_arr must be a GateArray";
  expectNetOperands("g_arr", {"g_out", "g_a", "g_b"});
}

// CHK2: nmos s_arr [3:0] (s_out, s_in, s_en);
TEST_F(PrimitiveInstanceArrayTest, SwitchArrayListsItsConnections) {
  const hldb::SwitchArray *const array = any_cast<hldb::SwitchArray>(getArray("s_arr"));
  ASSERT_NE(array, nullptr) << "s_arr must be a SwitchArray";
  expectNetOperands("s_arr", {"s_out", "s_in", "s_en"});
}

// CHK3: udp_and u_arr [3:0] (u_out, u_a, u_b);
TEST_F(PrimitiveInstanceArrayTest, UdpArrayListsItsConnections) {
  const hldb::UdpArray *const array = any_cast<hldb::UdpArray>(getArray("u_arr"));
  ASSERT_NE(array, nullptr) << "u_arr must be a UdpArray";
  ASSERT_NE(array->getUdpDefn(), nullptr);
  EXPECT_EQ(array->getUdpDefn()->getName(), std::string_view("udp_and"));
  expectNetOperands("u_arr", {"u_out", "u_a", "u_b"});
}

// The prototype gate of g_arr keeps its terminals: output g_out, inputs g_a and g_b (Sec 28.3.1).
TEST_F(PrimitiveInstanceArrayTest, PrototypeKeepsItsTerminals) {
  const hldb::GateArray *const array = any_cast<hldb::GateArray>(getArray("g_arr"));
  ASSERT_NE(array, nullptr);
  const hldb::Gate *const gate = array->getGate();
  ASSERT_NE(gate, nullptr);
  ASSERT_NE(gate->getPrimTerms(), nullptr);
  const std::vector<std::string_view> names = {"g_out", "g_a", "g_b"};
  ASSERT_EQ(gate->getPrimTerms()->size(), names.size());
  for (size_t i = 0; i < names.size(); ++i) {
    const hldb::PrimTerm *const term = gate->getPrimTerms()->at(i);
    EXPECT_EQ(term->getDirection(), (i == 0) ? vpiOutput : vpiInput) << "terminal " << i;
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(term->getExpr());
    ASSERT_NE(ref, nullptr) << "terminal " << i;
    EXPECT_EQ(ref->getName(), names[i]) << "terminal " << i;
  }
}

// CHK4: and c_arr [1:0] (c_out[1:0], {g_a[0], g_b[0]}, 1'b1);
// The list holds the expressions as written, not the selects each instance receives (Sec 28.3.6).
TEST_F(PrimitiveInstanceArrayTest, ConnectionsAreListedAsWritten) {
  const hldb::Operation *const op = getListOp(getArray("c_arr"));
  ASSERT_NE(op, nullptr) << "c_arr: vpiExpr must be an Operation with vpiOpType vpiListOp";
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 3u);

  const hldb::PartSelect *const ps = any_cast<hldb::PartSelect>(op->getOperands()->at(0));
  ASSERT_NE(ps, nullptr) << "operand 0 must be the part-select c_out[1:0]";
  const hldb::RefObj *const prefix = any_cast<hldb::RefObj>(ps->getPrefix());
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getName(), std::string_view("c_out"));
  ASSERT_NE(ps->getRange(), nullptr);
  const hldb::Constant *const left = any_cast<hldb::Constant>(ps->getRange()->getLeftExpr());
  const hldb::Constant *const right = any_cast<hldb::Constant>(ps->getRange()->getRightExpr());
  ASSERT_NE(left, nullptr);
  ASSERT_NE(right, nullptr);
  EXPECT_EQ(left->getDecompile(), std::string_view("1"));
  EXPECT_EQ(right->getDecompile(), std::string_view("0"));

  const hldb::Operation *const concat = any_cast<hldb::Operation>(op->getOperands()->at(1));
  ASSERT_NE(concat, nullptr) << "operand 1 must be the concatenation {g_a[0], g_b[0]}";
  EXPECT_EQ(concat->getOpType(), vpiConcatOp);
  ASSERT_NE(concat->getOperands(), nullptr);
  ASSERT_EQ(concat->getOperands()->size(), 2u);
  const std::vector<std::string_view> names = {"g_a", "g_b"};
  for (size_t i = 0; i < names.size(); ++i) {
    const hldb::BitSelect *const bs = any_cast<hldb::BitSelect>(concat->getOperands()->at(i));
    ASSERT_NE(bs, nullptr) << "concatenation operand " << i;
    const hldb::RefObj *const bsPrefix = any_cast<hldb::RefObj>(bs->getPrefix());
    ASSERT_NE(bsPrefix, nullptr) << "concatenation operand " << i;
    EXPECT_EQ(bsPrefix->getName(), names[i]) << "concatenation operand " << i;
  }

  const hldb::Constant *const constant = any_cast<hldb::Constant>(op->getOperands()->at(2));
  ASSERT_NE(constant, nullptr) << "operand 2 must be the constant 1'b1";
  EXPECT_EQ(constant->getDecompile(), std::string_view("1'b1"));
}

// CHK5: buf i_arr [3:0] (i_out, imp); -- imp is not declared, so it is an implicit net (Sec 6.10).
TEST_F(PrimitiveInstanceArrayTest, ImplicitNetIsListedByName) {
  const hldb::Operation *const op = getListOp(getArray("i_arr"));
  ASSERT_NE(op, nullptr) << "i_arr: vpiExpr must be an Operation with vpiOpType vpiListOp";
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 2u);
  const hldb::RefObj *const out = any_cast<hldb::RefObj>(op->getOperands()->at(0));
  ASSERT_NE(out, nullptr);
  EXPECT_EQ(out->getName(), std::string_view("i_out"));
  const hldb::RefObj *const imp = any_cast<hldb::RefObj>(op->getOperands()->at(1));
  ASSERT_NE(imp, nullptr);
  EXPECT_EQ(imp->getName(), std::string_view("imp"));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(PrimitiveInstanceArrayTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
