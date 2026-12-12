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

// Tests for tests/PortByName/dut.sv
//
//    1  module top();
//    2    logic [33:0] top_second[2];
//    3    logic [33:0] top_third[2];
//    4    logic [1:0]  top_first;
//    5    ibex_id_stage id_stage_i (
//    6        .third              ( top_third            ),
//    7        .first              ( top_first            ),
//    8        .second             ( top_second           )
//    9    );
//   11  endmodule
//   12  module ibex_id_stage (
//   13      input  logic [1:0]                first,
//   14      input  logic [33:0]               second[2],
//   15      output logic [33:0]               third[2]
//   16  );
//   17    logic [33:0] fourth[2];
//   18    assign third = fourth;
//   20  endmodule
//
// What the standard (IEEE 1800-2023) requires:
//   - 23.2.2.2: ibex_id_stage has three ANSI ports in list order first, second, third.
//   - 23.2.2.3: an input with a data type and no net type keyword is a net; an output with the
//     data type logic and no net type keyword is a variable. second and third carry an unpacked
//     dimension [2] (7.4.2: [2] is [0:1]) on the packed type logic [33:0].
//   - 23.3.2.2: a named port connection binds by port name, so the order the connections are
//     written in (third, first, second) does not matter: each one binds to the port of its name
//     and to the signal written inside its parentheses.
//   - 10.3.1: the continuous assignment drives third with fourth.
//
// Checked (definition model, getAllModules()):
//   - CompilesWithoutErrors, IdStagePortsInListOrder, InputsAreNetsOutputIsVariable,
//     PortTypesKeepPackedAndUnpackedDimensions, InstanceRefersToIbexIdStage,
//     NamedConnectionsBindByName, ThirdIsDrivenByFourth.
// Not checked:
//   - The order of the connections in the model: the standard does not define one.
//   - Whether top_third is driven through id_stage_i: that is a connection, and connections only
//     exist once the design is elaborated.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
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
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <utility>

namespace hlc {

class PortByNameTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PortByName.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static void expectConstRange(const hldb::Range *range, std::string_view left, std::string_view right,
                               std::string_view what) {
    ASSERT_NE(range, nullptr) << what;
    const hldb::Constant *const l = any_cast<hldb::Constant>(range->getLeftExpr());
    const hldb::Constant *const r = any_cast<hldb::Constant>(range->getRightExpr());
    ASSERT_NE(l, nullptr) << what;
    ASSERT_NE(r, nullptr) << what;
    EXPECT_EQ(l->getDecompile(), left) << what;
    EXPECT_EQ(r->getDecompile(), right) << what;
  }

  // The typespec is logic [33:0].
  static void expectLogic33To0(const hldb::Typespec *ts, std::string_view what) {
    const hldb::LogicTypespec *const logic = any_cast<hldb::LogicTypespec>(ts);
    ASSERT_NE(logic, nullptr) << what << ": element type is logic [33:0]";
    ASSERT_NE(logic->getRanges(), nullptr) << what;
    ASSERT_EQ(logic->getRanges()->size(), 1u) << what;
    expectConstRange(logic->getRanges()->at(0), "33", "0", what);
  }
};

TEST_F(PortByNameTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(PortByNameTest, IdStagePortsInListOrder) {
  const hldb::Module *const m = getModule("ibex_id_stage");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getPorts(), nullptr);
  ASSERT_EQ(m->getPorts()->size(), 3u);
  const std::pair<std::string_view, int32_t> expected[] = {
      {"first", vpiInput}, {"second", vpiInput}, {"third", vpiOutput}};
  for (size_t i = 0; i < 3; ++i) {
    const hldb::Port *const p = m->getPorts()->at(i);
    EXPECT_EQ(p->getName(), expected[i].first) << i;
    EXPECT_EQ(p->getDirection(), expected[i].second) << i;
    EXPECT_EQ(p->getPortIndex(), static_cast<int32_t>(i)) << i;
  }
}

TEST_F(PortByNameTest, InputsAreNetsOutputIsVariable) {
  const hldb::Module *const m = getModule("ibex_id_stage");
  ASSERT_NE(m, nullptr);
  for (std::string_view name : {"first", "second"}) {
    const hldb::Port *const p = hldb::findByName<hldb::Port>(name, m->getPorts());
    ASSERT_NE(p, nullptr) << name;
    const hldb::Any *const actual = hldb::getActual(p->getLowConn());
    ASSERT_NE(actual, nullptr) << name;
    EXPECT_EQ(actual->getAnyType(), hldb::AnyType::Net) << name << ": 23.2.2.3, an input with a data type is a net";
  }
  const hldb::Port *const third = hldb::findByName<hldb::Port>("third", m->getPorts());
  ASSERT_NE(third, nullptr);
  const hldb::Any *const actual = hldb::getActual(third->getLowConn());
  ASSERT_NE(actual, nullptr);
  EXPECT_EQ(actual->getAnyType(), hldb::AnyType::Variable) << "23.2.2.3: output logic is a variable";
}

TEST_F(PortByNameTest, PortTypesKeepPackedAndUnpackedDimensions) {
  const hldb::Module *const m = getModule("ibex_id_stage");
  ASSERT_NE(m, nullptr);

  const hldb::Port *const first = hldb::findByName<hldb::Port>("first", m->getPorts());
  ASSERT_NE(first, nullptr);
  const hldb::LogicTypespec *const firstTs = hldb::getTypespec<hldb::LogicTypespec>(first);
  ASSERT_NE(firstTs, nullptr) << "first is logic [1:0]";
  ASSERT_NE(firstTs->getRanges(), nullptr);
  ASSERT_EQ(firstTs->getRanges()->size(), 1u);
  expectConstRange(firstTs->getRanges()->at(0), "1", "0", "first");

  for (std::string_view name : {"second", "third"}) {
    const hldb::Port *const p = hldb::findByName<hldb::Port>(name, m->getPorts());
    ASSERT_NE(p, nullptr) << name;
    const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(p);
    ASSERT_NE(array, nullptr) << name << " has the unpacked dimension [2]";
    EXPECT_FALSE(array->getPacked()) << name;
    expectLogic33To0(hldb::getTypespec(array->getElemTypespec()), name);
  }
}

TEST_F(PortByNameTest, InstanceRefersToIbexIdStage) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const inst = hldb::findByName<hldb::RefInstance>("id_stage_i", top->getRefInstances());
  ASSERT_NE(inst, nullptr);
  const hldb::ModuleTypespec *const ts = hldb::getActual<hldb::ModuleTypespec>(inst);
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getModule(), getModule("ibex_id_stage"));
}

TEST_F(PortByNameTest, NamedConnectionsBindByName) {
  const hldb::Module *const top = getModule("top");
  const hldb::Module *const stage = getModule("ibex_id_stage");
  ASSERT_NE(top, nullptr);
  ASSERT_NE(stage, nullptr);
  const hldb::RefInstance *const inst = hldb::findByName<hldb::RefInstance>("id_stage_i", top->getRefInstances());
  ASSERT_NE(inst, nullptr);
  const std::pair<std::string_view, std::string_view> conns[] = {
      {"third", "top_third"}, {"first", "top_first"}, {"second", "top_second"}};
  for (const std::pair<std::string_view, std::string_view> &c : conns) {
    const hldb::NamedArgument *const arg = hldb::findByName<hldb::NamedArgument>(c.first, inst->getArguments());
    ASSERT_NE(arg, nullptr) << c.first;
    EXPECT_TRUE(arg->getConnByName()) << c.first;
    EXPECT_FALSE(arg->getWildcardConn()) << c.first;
    EXPECT_EQ(hldb::getActual(arg->getLowConn()), hldb::findByName<hldb::Port>(c.first, stage->getPorts()))
        << c.first << " binds to the port of that name";
    EXPECT_EQ(hldb::getActual(arg->getHighConn()), hldb::findByName<hldb::Variable>(c.second, top->getVariables()))
        << c.first << " binds to " << c.second;
  }
}

TEST_F(PortByNameTest, ThirdIsDrivenByFourth) {
  const hldb::Module *const m = getModule("ibex_id_stage");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const ca = m->getContAssigns()->at(0);
  EXPECT_EQ(hldb::getActual(ca->getLhs()), hldb::findByName<hldb::Variable>("third", m->getVariables()));
  const hldb::Variable *const fourth = hldb::findByName<hldb::Variable>("fourth", m->getVariables());
  ASSERT_NE(fourth, nullptr);
  EXPECT_EQ(hldb::getActual(ca->getRhs()), fourth);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
