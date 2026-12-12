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

// Tests for tests/PortPackage/dut.sv
//
//    1  package dm;
//    3   typedef struct packed {
//    4          logic [31:24] zero1;
//    5          logic         dataaccess;
//    6      } hartinfo_t;
//    8  endpackage
//   10  module dm_top #(
//   11      parameter int                 NrHarts          = 1
//   12  ) (
//   13      dm::hartinfo_t [NrHarts-1:0]  hartinfo_i
//   14  );
//   17  endmodule
//
// What the standard (IEEE 1800-2023) requires:
//   - 23.2.2.3: hartinfo_i is the first port of an ANSI list and has no direction: "If the direction
//     is not specified [for the first port], it shall default to inout." An inout port with a data
//     type and no net type is a net of the default net type. The file is legal.
//   - 7.4.1 / 26.3: its type is a packed array [NrHarts-1:0] of the packed structure dm::hartinfo_t
//     declared in package dm; the bound NrHarts-1 refers to the parameter NrHarts (6.20.2).
//   - 7.2.1: hartinfo_t has the members zero1 and dataaccess, in that order.
//
// Checked (definition model, getAllModules()):
//   - CompilesWithoutErrors, HartinfoTIsPackedStruct, HartinfoIDefaultsToInout,
//     HartinfoIIsAnInoutNet, HartinfoIIsPackedArrayOfDmHartinfoT.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/struct.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/typespec_member.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class PortPackageTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PortPackage.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getDmTop() {
    return hldb::findByDefName<hldb::Module>("dm_top", m_design->getAllModules());
  }

  static const hldb::TypedefTypespec *getHartinfoT() {
    const hldb::Package *const p = hldb::findByName<hldb::Package>("dm", m_design->getAllPackages());
    return (p == nullptr) ? nullptr : hldb::findByName<hldb::TypedefTypespec>("hartinfo_t", p->getTypespecs());
  }

  static const hldb::Port *getHartinfoI() {
    const hldb::Module *const m = getDmTop();
    if ((m == nullptr) || (m->getPorts() == nullptr) || (m->getPorts()->size() != 1)) return nullptr;
    return m->getPorts()->at(0);
  }
};

TEST_F(PortPackageTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(PortPackageTest, HartinfoTIsPackedStruct) {
  const hldb::Struct *const s = hldb::getReferenced<hldb::Struct>(getHartinfoT());
  ASSERT_NE(s, nullptr) << "dm declares the struct hartinfo_t";
  EXPECT_TRUE(s->getPacked());
  ASSERT_NE(s->getMembers(), nullptr);
  ASSERT_EQ(s->getMembers()->size(), 2u);
  EXPECT_EQ(s->getMembers()->at(0)->getName(), std::string_view("zero1"));
  EXPECT_EQ(s->getMembers()->at(1)->getName(), std::string_view("dataaccess"));
}

TEST_F(PortPackageTest, HartinfoIDefaultsToInout) {
  const hldb::Port *const p = getHartinfoI();
  ASSERT_NE(p, nullptr) << "dm_top has exactly one port";
  EXPECT_EQ(p->getName(), std::string_view("hartinfo_i"));
  EXPECT_EQ(p->getDirection(), vpiInout) << "23.2.2.3: the first port's direction defaults to inout";
}

TEST_F(PortPackageTest, HartinfoIIsAnInoutNet) {
  const hldb::Port *const p = getHartinfoI();
  ASSERT_NE(p, nullptr);
  const hldb::Net *const net = hldb::getActual<hldb::Net>(p->getLowConn());
  ASSERT_NE(net, nullptr) << "23.2.2.3: an inout port is a net";
  EXPECT_EQ(net->getNetType(), vpiWire);
}

TEST_F(PortPackageTest, HartinfoIIsPackedArrayOfDmHartinfoT) {
  const hldb::Port *const p = getHartinfoI();
  ASSERT_NE(p, nullptr);
  const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(p);
  ASSERT_NE(array, nullptr) << "hartinfo_i is hartinfo_t [NrHarts-1:0]";
  EXPECT_TRUE(array->getPacked());
  ASSERT_NE(getHartinfoT(), nullptr);
  EXPECT_EQ(hldb::getTypespec(array->getElemTypespec()), getHartinfoT()) << "26.3: dm::hartinfo_t";
  ASSERT_NE(array->getRange(), nullptr);
  const hldb::Operation *const left = any_cast<hldb::Operation>(array->getRange()->getLeftExpr());
  ASSERT_NE(left, nullptr) << "the left bound is NrHarts-1";
  EXPECT_EQ(left->getOpType(), vpiSubOp);
  ASSERT_NE(left->getOperands(), nullptr);
  ASSERT_EQ(left->getOperands()->size(), 2u);
  const hldb::Module *const m = getDmTop();
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(hldb::getActual(left->getOperands()->at(0)),
            hldb::findByName<hldb::Parameter>("NrHarts", m->getParameters()));
  const hldb::Constant *const right = any_cast<hldb::Constant>(array->getRange()->getRightExpr());
  ASSERT_NE(right, nullptr);
  EXPECT_EQ(right->getDecompile(), std::string_view("0"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
