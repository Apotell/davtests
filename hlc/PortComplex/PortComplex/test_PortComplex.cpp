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

// Tests for tests/PortComplex/dut.sv
//
//    1  package pr_pkg;
//    2    typedef struct packed {
//    3      logic alert_p;
//    4      logic alert_n;
//    5    } alert_tx_t;
//    7  endpackage
//    9  module dut(
//   10  output pr_pkg::alert_tx_t [2:0] alert_tx_o
//   11  );
//   13  endmodule
//   15  package dm;
//   16  typedef struct packed {
//   17    logic [31:24] zero1;
//   18    logic [23:20] nscratch;
//   19    logic [19:17] zero0;
//   20    logic         dataaccess;
//   21    logic [15:12] datasize;
//   22    logic [11:0]  dataaddr;
//   23  } hartinfo_t;
//   24  endpackage
//   26  module dut2 #(
//   27  parameter int unsigned        NrHarts          = 1
//   28  )
//   29  (
//   30    input dm::hartinfo_t [NrHarts-1:0]       hartinfo_i,
//   31    input dm::hartinfo_t                     hart_info_i_without_range
//   32  );
//   33  endmodule
//
// What the standard (IEEE 1800-2023) requires:
//   - 7.2.1: each typedef is a packed structure; its members keep declaration order.
//   - 7.4.1: a packed dimension may follow a user-defined packed type, so alert_tx_o is a packed
//     array [2:0] of pr_pkg::alert_tx_t and hartinfo_i a packed array [NrHarts-1:0] of
//     dm::hartinfo_t. 26.3: the class scope resolution operator pkg::name binds to the
//     declaration in that package.
//   - 23.2.2.3: an output with a data type and no net type is a variable; an input with a data type
//     and no net type is a net.
//   - 6.20.2: NrHarts is an int unsigned parameter with the default 1; the bound NrHarts-1 refers to it.
//
// Checked (definition model, getAllModules()):
//   - CompilesWithoutErrors, AlertTxTIsPackedStruct, HartinfoTIsPackedStructInOrder,
//     DutPortIsPackedArrayOfAlertTxT, NrHartsIsIntUnsignedDefaultOne,
//     HartinfoIIsPackedArrayBoundByNrHarts, HartInfoWithoutRangeIsHartinfoT.
// Not checked:
//   - The width of the ports: the bound NrHarts-1 has a value only once parameters are resolved for
//     an instance, and dut2 is never instantiated.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/int_typespec.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/typespec_member.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class PortComplexTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PortComplex.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::TypedefTypespec *getTypedef(std::string_view pkg, std::string_view name) {
    const hldb::Package *const p = hldb::findByName<hldb::Package>(pkg, m_design->getAllPackages());
    if (p == nullptr) return nullptr;
    return hldb::findByName<hldb::TypedefTypespec>(name, p->getTypespecs());
  }

  // The struct a typedef names, or nullptr.
  static const hldb::Struct *getStruct(const hldb::TypedefTypespec *td) {
    return hldb::getReferenced<hldb::Struct>(td);
  }

  static void expectMembers(const hldb::Struct *s, const std::vector<std::string_view> &names) {
    ASSERT_NE(s, nullptr);
    EXPECT_TRUE(s->getPacked()) << "7.2.1: struct packed";
    ASSERT_NE(s->getMembers(), nullptr);
    ASSERT_EQ(s->getMembers()->size(), names.size());
    for (size_t i = 0; i < names.size(); ++i) {
      EXPECT_EQ(s->getMembers()->at(i)->getName(), names[i]) << i;
    }
  }
};

TEST_F(PortComplexTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(PortComplexTest, AlertTxTIsPackedStruct) {
  const hldb::TypedefTypespec *const td = getTypedef("pr_pkg", "alert_tx_t");
  ASSERT_NE(td, nullptr) << "pr_pkg declares alert_tx_t";
  expectMembers(getStruct(td), {"alert_p", "alert_n"});
}

TEST_F(PortComplexTest, HartinfoTIsPackedStructInOrder) {
  const hldb::TypedefTypespec *const td = getTypedef("dm", "hartinfo_t");
  ASSERT_NE(td, nullptr) << "dm declares hartinfo_t";
  expectMembers(getStruct(td), {"zero1", "nscratch", "zero0", "dataaccess", "datasize", "dataaddr"});
}

TEST_F(PortComplexTest, DutPortIsPackedArrayOfAlertTxT) {
  const hldb::Module *const m = getModule("dut");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getPorts(), nullptr);
  ASSERT_EQ(m->getPorts()->size(), 1u);
  const hldb::Port *const p = m->getPorts()->at(0);
  EXPECT_EQ(p->getName(), std::string_view("alert_tx_o"));
  EXPECT_EQ(p->getDirection(), vpiOutput);

  const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(p);
  ASSERT_NE(array, nullptr) << "alert_tx_o is alert_tx_t [2:0]";
  EXPECT_TRUE(array->getPacked()) << "7.4.1: [2:0] is a packed dimension";
  ASSERT_NE(array->getRange(), nullptr);
  const hldb::Constant *const l = any_cast<hldb::Constant>(array->getRange()->getLeftExpr());
  const hldb::Constant *const r = any_cast<hldb::Constant>(array->getRange()->getRightExpr());
  ASSERT_NE(l, nullptr);
  ASSERT_NE(r, nullptr);
  EXPECT_EQ(l->getDecompile(), std::string_view("2"));
  EXPECT_EQ(r->getDecompile(), std::string_view("0"));
  EXPECT_EQ(hldb::getTypespec(array->getElemTypespec()), getTypedef("pr_pkg", "alert_tx_t"))
      << "26.3: pr_pkg::alert_tx_t binds to the typedef in pr_pkg";

  const hldb::Any *const actual = hldb::getActual(p->getLowConn());
  ASSERT_NE(actual, nullptr);
  EXPECT_EQ(actual->getAnyType(), hldb::AnyType::Variable) << "23.2.2.3: an output with a data type is a variable";
}

TEST_F(PortComplexTest, NrHartsIsIntUnsignedDefaultOne) {
  const hldb::Module *const m = getModule("dut2");
  ASSERT_NE(m, nullptr);
  const hldb::Parameter *const nr = hldb::findByName<hldb::Parameter>("NrHarts", m->getParameters());
  ASSERT_NE(nr, nullptr);
  const hldb::IntTypespec *const ts = hldb::getTypespec<hldb::IntTypespec>(nr);
  ASSERT_NE(ts, nullptr) << "NrHarts is an int";
  EXPECT_FALSE(ts->getSigned()) << "int unsigned";
  const hldb::Constant *const def = any_cast<hldb::Constant>(nr->getExpr());
  ASSERT_NE(def, nullptr);
  EXPECT_EQ(def->getDecompile(), std::string_view("1"));
}

TEST_F(PortComplexTest, HartinfoIIsPackedArrayBoundByNrHarts) {
  const hldb::Module *const m = getModule("dut2");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getPorts(), nullptr);
  ASSERT_EQ(m->getPorts()->size(), 2u);
  const hldb::Port *const p = m->getPorts()->at(0);
  EXPECT_EQ(p->getName(), std::string_view("hartinfo_i"));
  EXPECT_EQ(p->getDirection(), vpiInput);

  const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(p);
  ASSERT_NE(array, nullptr) << "hartinfo_i is hartinfo_t [NrHarts-1:0]";
  EXPECT_TRUE(array->getPacked());
  EXPECT_EQ(hldb::getTypespec(array->getElemTypespec()), getTypedef("dm", "hartinfo_t"));
  ASSERT_NE(array->getRange(), nullptr);
  const hldb::Operation *const left = any_cast<hldb::Operation>(array->getRange()->getLeftExpr());
  ASSERT_NE(left, nullptr) << "the left bound is NrHarts-1";
  EXPECT_EQ(left->getOpType(), vpiSubOp);
  ASSERT_NE(left->getOperands(), nullptr);
  ASSERT_EQ(left->getOperands()->size(), 2u);
  EXPECT_EQ(hldb::getActual(left->getOperands()->at(0)),
            hldb::findByName<hldb::Parameter>("NrHarts", m->getParameters()));
  const hldb::Constant *const right = any_cast<hldb::Constant>(array->getRange()->getRightExpr());
  ASSERT_NE(right, nullptr);
  EXPECT_EQ(right->getDecompile(), std::string_view("0"));

  const hldb::Any *const actual = hldb::getActual(p->getLowConn());
  ASSERT_NE(actual, nullptr);
  EXPECT_EQ(actual->getAnyType(), hldb::AnyType::Net) << "23.2.2.3: an input with a data type is a net";
}

TEST_F(PortComplexTest, HartInfoWithoutRangeIsHartinfoT) {
  const hldb::Module *const m = getModule("dut2");
  ASSERT_NE(m, nullptr);
  const hldb::Port *const p = hldb::findByName<hldb::Port>("hart_info_i_without_range", m->getPorts());
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getDirection(), vpiInput);
  EXPECT_EQ(p->getPortIndex(), 1);
  EXPECT_EQ(hldb::getTypespec(p), getTypedef("dm", "hartinfo_t")) << "no packed dimension";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
