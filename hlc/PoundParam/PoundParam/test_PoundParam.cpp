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

// Tests for tests/PoundParam/dut.v
//
//    2  module dffr (din, clk, rst, q, se, si, so);
//    5  parameter SIZE = 1;
//    7  input  [SIZE-1:0]  din ;  // data in
//    9  input              clk ;  // clk or scan clk
//   10  input              rst ;  // reset
//   12  output [SIZE-1:0]  q ;    // output
//   14  input              se ;   // scan-enable
//   15  input  [SIZE-1:0]  si ;   // scan-input
//   16  output [SIZE-1:0]  so ;   // scan-output
//   18  reg    [SIZE-1:0]  q ;
//   20  `ifdef NO_SCAN
//   21  always @ (posedge clk)
//   22    q[SIZE-1:0]  <= ((rst) ? {SIZE{1'b0}}  : din[SIZE-1:0] );
//   23  `else
//   26  always @ (posedge clk)
//   28    q[SIZE-1:0]  <= se ? si[SIZE-1:0] : ((rst) ? {SIZE{1'b0}}  : din[SIZE-1:0] );
//   30  assign so[SIZE-1:0] = q[SIZE-1:0] ;
//   31  `endif
//   33  endmodule // dffr
//   35  module test(pv1,pv2,next_pv,clk,reset,se);
//   36  output [3:0] pv1,pv2,next_pv;
//   37  input clk,reset,se;
//   39   dffr #4  park_reg(.din  (next_pv[3:0]),
//   40                      .clk  (clk),
//   41                      .q    (pv1[3:0]),
//   42                      .rst  (reset),
//   43                      .se   (se), .si(), .so());
//   45   dffr #4 logic(.din  (next_pv[3:0]),
//   ...                    (same connections, .q(pv2[3:0]))
//   51  endmodule
//
// What the standard (IEEE 1800-2023) requires:
//   - 23.2.2.1: dffr has the non-ANSI ports din, clk, rst, q, se, si, so in list order; q is
//     redeclared reg, so it is a variable (23.2.2.1 allows the port and data type declarations to
//     be separate); the other ports are wire nets.
//   - 22.6: NO_SCAN is not defined, so only the `else branch is compiled: one always procedure and
//     the continuous assignment to so.
//   - 23.3.2.2: each instance connects its ports by name; ".si()" and ".so()" name the port and
//     leave it unconnected. din and q are connected to part selects [3:0] of test's nets.
//   - The file is Verilog (.v); "logic" is an ordinary identifier in IEEE 1364-2005, so the second
//     instance is named logic (22.14 of 1800-2023 describes keyword sets per standard version).
//
// Checked (definition model, getAllModules()):
//   - CompilesWithoutErrors, DffrPortsInListOrder, QIsAVariableOthersAreNets,
//     OnlyTheElseBranchIsCompiled, BothInstancesReferToDffr, NamedConnectionsBindByName,
//     SiAndSoAreExplicitlyUnconnected, PoundFourIsKept.
// Not checked:
//   - Whether "#4" overrides SIZE. The formal syntax of a module instance only has
//     "#( list_of_parameter_value_assignments )" (A.4.1.1); "#4" without parentheses is a legacy form.
//     The test only checks that the model keeps the 4, as a delay or as a parameter value.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/part_select.h>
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

class PoundParamTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PoundParam.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::RefInstance *getInst(std::string_view name) {
    const hldb::Module *const test = getModule("test");
    return (test == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, test->getRefInstances());
  }
};

TEST_F(PoundParamTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(PoundParamTest, DffrPortsInListOrder) {
  const hldb::Module *const m = getModule("dffr");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getPorts(), nullptr);
  ASSERT_EQ(m->getPorts()->size(), 7u);
  const std::pair<std::string_view, int32_t> expected[] = {{"din", vpiInput}, {"clk", vpiInput}, {"rst", vpiInput},
                                                           {"q", vpiOutput},  {"se", vpiInput},  {"si", vpiInput},
                                                           {"so", vpiOutput}};
  for (size_t i = 0; i < 7; ++i) {
    EXPECT_EQ(m->getPorts()->at(i)->getName(), expected[i].first) << i;
    EXPECT_EQ(m->getPorts()->at(i)->getDirection(), expected[i].second) << expected[i].first;
  }
}

TEST_F(PoundParamTest, QIsAVariableOthersAreNets) {
  const hldb::Module *const m = getModule("dffr");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getPorts(), nullptr);
  for (const hldb::Port *const p : *m->getPorts()) {
    const hldb::Any *const object = hldb::getActual(p->getLowConn());
    ASSERT_NE(object, nullptr) << p->getName();
    if (p->getName() == std::string_view("q")) {
      EXPECT_EQ(object->getAnyType(), hldb::AnyType::Variable) << "q is redeclared reg";
    } else {
      const hldb::Net *const net = any_cast<hldb::Net>(object);
      ASSERT_NE(net, nullptr) << p->getName() << " is a net";
      EXPECT_EQ(net->getNetType(), vpiWire) << p->getName();
    }
  }
}

TEST_F(PoundParamTest, OnlyTheElseBranchIsCompiled) {
  const hldb::Module *const m = getModule("dffr");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getProcesses(), nullptr);
  EXPECT_EQ(m->getProcesses()->size(), 1u) << "22.6: only one of the two always procedures is compiled";
  ASSERT_NE(m->getContAssigns(), nullptr) << "the `else branch holds 'assign so[SIZE-1:0] = q[SIZE-1:0]'";
  ASSERT_EQ(m->getContAssigns()->size(), 1u);
  const hldb::PartSelect *const lhs = any_cast<hldb::PartSelect>(m->getContAssigns()->at(0)->getLhs());
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(hldb::getActual(lhs->getPrefix()), hldb::findByName<hldb::Net>("so", m->getNets()));
  const hldb::PartSelect *const rhs = any_cast<hldb::PartSelect>(m->getContAssigns()->at(0)->getRhs());
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(hldb::getActual(rhs->getPrefix()), hldb::findByName<hldb::Variable>("q", m->getVariables()));
}

TEST_F(PoundParamTest, BothInstancesReferToDffr) {
  for (std::string_view name : {"park_reg", "logic"}) {
    const hldb::RefInstance *const inst = getInst(name);
    ASSERT_NE(inst, nullptr) << name;
    const hldb::ModuleTypespec *const ts = hldb::getActual<hldb::ModuleTypespec>(inst);
    ASSERT_NE(ts, nullptr) << name;
    ASSERT_NE(ts->getModule(), nullptr) << name;
    EXPECT_EQ(ts->getModule()->getDefName(), std::string_view("dffr")) << name;
  }
}

TEST_F(PoundParamTest, NamedConnectionsBindByName) {
  const hldb::Module *const test = getModule("test");
  const hldb::Module *const dffr = getModule("dffr");
  ASSERT_NE(test, nullptr);
  ASSERT_NE(dffr, nullptr);
  const std::pair<std::string_view, std::string_view> instances[] = {{"park_reg", "pv1"}, {"logic", "pv2"}};
  for (const std::pair<std::string_view, std::string_view> &i : instances) {
    const hldb::RefInstance *const inst = getInst(i.first);
    ASSERT_NE(inst, nullptr) << i.first;
    for (std::string_view port : {"din", "clk", "q", "rst", "se"}) {
      const hldb::NamedArgument *const arg = hldb::findByName<hldb::NamedArgument>(port, inst->getArguments());
      ASSERT_NE(arg, nullptr) << i.first << "." << port;
      EXPECT_TRUE(arg->getConnByName()) << i.first << "." << port;
      const hldb::Port *const p = hldb::getActual<hldb::Port>(arg->getLowConn());
      ASSERT_NE(p, nullptr) << i.first << "." << port;
      EXPECT_EQ(p->getName(), port);
    }
    const std::pair<std::string_view, std::string_view> selects[] = {{"din", "next_pv"}, {"q", i.second}};
    for (const std::pair<std::string_view, std::string_view> &s : selects) {
      const hldb::NamedArgument *const arg = hldb::findByName<hldb::NamedArgument>(s.first, inst->getArguments());
      ASSERT_NE(arg, nullptr);
      const hldb::PartSelect *const ps = any_cast<hldb::PartSelect>(arg->getHighConn());
      ASSERT_NE(ps, nullptr) << i.first << "." << s.first << " is connected to " << s.second << "[3:0]";
      EXPECT_EQ(hldb::getActual(ps->getPrefix()), hldb::findByName<hldb::Net>(s.second, test->getNets()));
    }
    const std::pair<std::string_view, std::string_view> refs[] = {{"clk", "clk"}, {"rst", "reset"}, {"se", "se"}};
    for (const std::pair<std::string_view, std::string_view> &r : refs) {
      const hldb::NamedArgument *const arg = hldb::findByName<hldb::NamedArgument>(r.first, inst->getArguments());
      ASSERT_NE(arg, nullptr);
      EXPECT_EQ(hldb::getActual(arg->getHighConn()), hldb::findByName<hldb::Net>(r.second, test->getNets()))
          << i.first << "." << r.first;
    }
  }
}

TEST_F(PoundParamTest, SiAndSoAreExplicitlyUnconnected) {
  for (std::string_view name : {"park_reg", "logic"}) {
    const hldb::RefInstance *const inst = getInst(name);
    ASSERT_NE(inst, nullptr) << name;
    for (std::string_view port : {"si", "so"}) {
      const hldb::NamedArgument *const arg = hldb::findByName<hldb::NamedArgument>(port, inst->getArguments());
      ASSERT_NE(arg, nullptr) << name << ": ." << port << "() names the port";
      EXPECT_TRUE(arg->getConnByName()) << name << "." << port;
      EXPECT_EQ(arg->getHighConn(), nullptr) << name << "." << port << " is left unconnected";
    }
  }
}

TEST_F(PoundParamTest, PoundFourIsKept) {
  for (std::string_view name : {"park_reg", "logic"}) {
    const hldb::RefInstance *const inst = getInst(name);
    ASSERT_NE(inst, nullptr) << name;
    const hldb::Constant *const delay = any_cast<hldb::Constant>(inst->getDelay());
    bool kept = (delay != nullptr) && (delay->getDecompile() == std::string_view("4"));
    if (!kept) {
      const hldb::ModuleTypespec *const ts = hldb::getActual<hldb::ModuleTypespec>(inst);
      const hldb::Module *const m = (ts == nullptr) ? nullptr : ts->getModule();
      const hldb::Parameter *const size =
          (m == nullptr) ? nullptr : hldb::findByName<hldb::Parameter>("SIZE", m->getParameters());
      const hldb::Constant *const value = (size == nullptr) ? nullptr : any_cast<hldb::Constant>(size->getExpr());
      kept = (value != nullptr) && (value->getDecompile() == std::string_view("4"));
    }
    EXPECT_TRUE(kept) << name << ": the 4 of '#4' is lost";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
