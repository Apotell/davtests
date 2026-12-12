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

// Tests for tests/Google/chapter-23/23.2.2--ic_err_port_declarations.sv
// Expected results follow IEEE 1800-2023 (6.6.8, 23.2.2, 23.3.3, 23.3.3.4, 23.3.3.7,
// 23.3.3.7.1, 23.3.3.7.2, 37.17); they are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - ERR1 line 32: 'input interconnect signed [3:0] a' -> CompIllegalSignedInterconnectPort
//     (23.2.2.1: it shall be illegal to specify signed for an interconnect port)
//   - ERR2 line 36: default value on an interconnect port -> CompIllegalInterconnectPortDefault or
//     CompIllegalPortInitializer (23.2.2.4: a default shall not be specified for an interconnect port)
//   - ERR3 line 41: assign to interconnect port y -> CompIllegalInterconnectUse (6.6.8)
//   - ERR4 line 47: always_comb reads interconnect port a -> CompIllegalInterconnectUse
//   - ERR5 line 52: $display of interconnect port a -> CompIllegalInterconnectUse
//   - The ports keep their direction and interconnect kind
// Not checked:
//   - The diagnostic code is HLC's choice; each test uses the code HLC defines for that rule
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: ic_err_port_declarations
//  19  :description: illegal interconnect port declarations and uses inside the module
//  20  :should_fail_because: interconnect ports cannot be signed, have defaults, or be used in assignments or
//  procedural code 21  :tags: 23.2.2 22  */ 23 24  // Errors in this file: 25  //   ERR1: signed specified on an
//  interconnect port 26  //   ERR2: default value specified on an interconnect input port 27  //   ERR3: interconnect
//  output port assigned with a continuous assign 28  //   ERR4: interconnect input port read in an always_comb block 29
//  //   ERR5: interconnect input port printed with $display 30 31  // ERR1 32  module m1(input interconnect signed
//  [3:0] a); 33  endmodule 34 35  // ERR2 36  module m2(input interconnect b = 1'b0); 37  endmodule 38 39  // ERR3 40
//  module m3(output interconnect y); 41    assign y = 1'b1; 42  endmodule 43 44  // ERR4 45  module m4(input
//  interconnect a); 46    logic r; 47    always_comb r = a; 48  endmodule 49 50  // ERR5 51  module m5(input
//  interconnect a); 52    initial $display("%b", a); 53  endmodule 54 55  module top; 56    wire [3:0] w4; 57    wire
//  w; 58    m1 u1(w4); 59    m2 u2(w); 60    m3 u3(w); 61    m4 u4(w); 62    m5 u5(w); 63  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class IcErrPortDeclarationsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "23.2.2--ic_err_port_declarations.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Definition of module 'top'.
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // Net 'name' declared directly in 'scope' (module, interface, begin or generate block).
  static const hldb::Net *getNet(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Net>(name, hldb::getNets(scope));
  }

  // Instance 'name' instantiated directly in the module/interface 'scope'.
  static const hldb::RefInstance *getInst(const hldb::Any *scope, std::string_view name) {
    if (const hldb::Module *const m = any_cast<hldb::Module>(scope)) {
      return hldb::findByName<hldb::RefInstance>(name, m->getRefInstances());
    }
    if (const hldb::Interface *const i = any_cast<hldb::Interface>(scope)) {
      return hldb::findByName<hldb::RefInstance>(name, i->getRefInstances());
    }
    return nullptr;
  }

  // The module or interface typespec an instance refers to.
  static const hldb::Typespec *getInstTypespec(const hldb::RefInstance *inst) {
    return ((inst == nullptr) || (inst->getTypespec() == nullptr)) ? nullptr : inst->getTypespec()->getActual();
  }

  // Name of the module/interface definition an instance refers to.
  static std::string_view getInstDefName(const hldb::RefInstance *inst) {
    return hldb::getDefName(getInstTypespec(inst));
  }

  // The module or interface definition an instance refers to.
  static const hldb::Any *getInstDefinition(const hldb::RefInstance *inst) {
    const hldb::Typespec *const ts = getInstTypespec(inst);
    if (const hldb::ModuleTypespec *const mts = any_cast<hldb::ModuleTypespec>(ts)) {
      if (mts->getModule() != nullptr) return mts->getModule();
    }
    if (const hldb::InterfaceTypespec *const its = any_cast<hldb::InterfaceTypespec>(ts)) {
      if (its->getInterface() != nullptr) return its->getInterface();
    }
    const std::string_view def = getInstDefName(inst);
    if (const hldb::Module *const m = hldb::findByDefName<hldb::Module>(def, m_design->getAllModules())) return m;
    return hldb::findByDefName<hldb::Interface>(def, m_design->getAllInterfaces());
  }

  // The expression the parent connects to port 'port' of 'inst' (vpiHighConn): a named, .name or .*
  // connection is matched by port name; a positional one by the port's position in the definition.
  static const hldb::Any *getHighConn(const hldb::RefInstance *inst, std::string_view port) {
    if ((inst == nullptr) || (inst->getArguments() == nullptr)) return nullptr;
    if (const hldb::NamedArgument *const na = hldb::findByName<hldb::NamedArgument>(port, inst->getArguments())) {
      return na->getHighConn();
    }
    const hldb::PortCollection *const ports = hldb::getPorts(getInstDefinition(inst));
    if (ports == nullptr) return nullptr;
    for (size_t i = 0; i < ports->size(); ++i) {
      if (ports->at(i)->getName() == port) {
        return (i < inst->getArguments()->size()) ? inst->getArguments()->at(i)->getHighConn() : nullptr;
      }
    }
    return nullptr;
  }

  // Strips every select (bit, part, indexed part) and returns what the innermost reference is bound to.
  static const hldb::Any *getRootActual(const hldb::Any *expr) {
    while (expr != nullptr) {
      if (const hldb::Select *const sel = any_cast<hldb::Select>(expr)) {
        expr = sel->getPrefix();
        continue;
      }
      if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return ref->getActual();
      return expr;
    }
    return nullptr;
  }

  // Walks generate statements/blocks and collects every instance named 'inst' and every net named 'net'
  // found inside them.
  static void walkGenerate(const hldb::Any *item, std::string_view inst, std::string_view net,
                           std::vector<const hldb::RefInstance *> *insts, std::vector<const hldb::Net *> *nets) {
    if (item == nullptr) return;
    if (const hldb::RefInstance *const ri = any_cast<hldb::RefInstance>(item)) {
      if (ri->getName() == inst) insts->emplace_back(ri);
      return;
    }
    if (const hldb::Net *const n = hldb::findByName<hldb::Net>(net, hldb::getNets(item))) nets->emplace_back(n);
    const hldb::AnyCollection *stmts = nullptr;
    if (const hldb::GenFor *const g = any_cast<hldb::GenFor>(item)) {
      walkGenerate(g->getStmt(), inst, net, insts, nets);
    } else if (const hldb::GenIf *const g = any_cast<hldb::GenIf>(item)) {
      walkGenerate(g->getStmt(), inst, net, insts, nets);
    } else if (const hldb::GenIfElse *const g = any_cast<hldb::GenIfElse>(item)) {
      walkGenerate(g->getStmt(), inst, net, insts, nets);
      walkGenerate(g->getElseStmt(), inst, net, insts, nets);
    } else if (const hldb::GenRegion *const g = any_cast<hldb::GenRegion>(item)) {
      stmts = g->getStmts();
    } else if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(item)) {
      // IEEE 1800-2023 Sec 37.85: a generate block lists its instances and nested generate constructs
      // by kind, not as statements.
      if (g->getRefInstances() != nullptr) {
        for (const hldb::RefInstance *const ri : *g->getRefInstances()) walkGenerate(ri, inst, net, insts, nets);
      }
      stmts = g->getGenStmts();
    } else if (const hldb::Begin *const g = any_cast<hldb::Begin>(item)) {
      stmts = g->getStmts();
    }
    if (stmts != nullptr) {
      for (const hldb::Any *const s : *stmts) walkGenerate(s, inst, net, insts, nets);
    }
  }

  // All instances named 'inst' and nets named 'net' inside the generate constructs of module 'mod'.
  static void collectFromGenerate(const hldb::Module *mod, std::string_view inst, std::string_view net,
                                  std::vector<const hldb::RefInstance *> *insts, std::vector<const hldb::Net *> *nets) {
    if ((mod == nullptr) || (mod->getGenStmts() == nullptr)) return;
    for (const hldb::Any *const g : *mod->getGenStmts()) walkGenerate(g, inst, net, insts, nets);
  }

  // Port 'name' of 'mod' has direction 'dir' and its internal net (lowconn) is an interconnect.
  static void expectInterconnectPort(const hldb::Module *mod, std::string_view name, int32_t dir) {
    ASSERT_NE(mod, nullptr);
    const hldb::Port *const port = hldb::findByName<hldb::Port>(name, mod->getPorts());
    ASSERT_NE(port, nullptr) << "port " << name << " not found in " << mod->getDefName();
    EXPECT_EQ(port->getDirection(), dir) << name;
    const hldb::Net *const net = getNet(mod, name);
    ASSERT_NE(net, nullptr) << "no net for port " << name;
    EXPECT_EQ(net->getNetType(), vpiInterconnect) << name << " is an interconnect port";
    EXPECT_EQ(getRootActual(port->getLowConn()), net) << name << ": the port's internal connection is its net";
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// ERR1: module m1(input interconnect signed [3:0] a);
TEST_F(IcErrPortDeclarationsTest, SignedInterconnectPortIsRejected) {
  EXPECT_FALSE(findEvents(EventType::CompIllegalSignedInterconnectPort, 32).empty())
      << "line 32: signed is illegal on an interconnect port";
}

// ERR2: module m2(input interconnect b = 1'b0);
// Either diagnostic names a rule the line breaks, so either one is accepted.
TEST_F(IcErrPortDeclarationsTest, InterconnectPortDefaultIsRejected) {
  const bool first = !findEvents(EventType::CompIllegalInterconnectPortDefault, 36).empty();
  const bool second = !findEvents(EventType::CompIllegalPortInitializer, 36).empty();
  EXPECT_TRUE(first || second) << "line 36: an interconnect port cannot have a default value";
}

// ERR3: assign y = 1'b1; with output interconnect y
TEST_F(IcErrPortDeclarationsTest, AssignToInterconnectPortIsRejected) {
  EXPECT_FALSE(findEvents(EventType::CompIllegalInterconnectUse, 41).empty())
      << "line 41: an interconnect port cannot be assigned";
}

// ERR4: always_comb r = a; with input interconnect a
TEST_F(IcErrPortDeclarationsTest, ProceduralReadOfInterconnectPortIsRejected) {
  EXPECT_FALSE(findEvents(EventType::CompIllegalInterconnectUse, 47).empty())
      << "line 47: an interconnect port cannot be used in procedural code";
}

// ERR5: initial $display("%b", a);
TEST_F(IcErrPortDeclarationsTest, DisplayOfInterconnectPortIsRejected) {
  EXPECT_FALSE(findEvents(EventType::CompIllegalInterconnectUse, 52).empty())
      << "line 52: an interconnect port cannot be used in procedural code";
}

// The illegal uses must not change how the ports are modeled.
TEST_F(IcErrPortDeclarationsTest, PortsAreInterconnect) {
  expectInterconnectPort(getModule("m1"), "a", vpiInput);
  expectInterconnectPort(getModule("m2"), "b", vpiInput);
  expectInterconnectPort(getModule("m3"), "y", vpiOutput);
  expectInterconnectPort(getModule("m4"), "a", vpiInput);
  expectInterconnectPort(getModule("m5"), "a", vpiInput);
}

TEST_F(IcErrPortDeclarationsTest, InterconnectPortErrorsAtTheirPositions) {
  EXPECT_NE(findEvent(EventType::CompIllegalSignedInterconnectPort, "a", 32, 43), nullptr)
      << "IEEE 1800-2023 23.2.2.1: signed shall not be specified for an interconnect port";
  EXPECT_NE(findEvent(EventType::CompIllegalInterconnectPortDefault, "b", 36, 34), nullptr)
      << "IEEE 1800-2023 23.2.2.4: a default shall not be specified for an interconnect port";
  EXPECT_NE(findEvent(EventType::CompIllegalInterconnectUse, "y", 41, 10), nullptr)
      << "IEEE 1800-2023 6.6.8: an interconnect is only legal in an all-interconnect net_lvalue";
  EXPECT_NE(findEvent(EventType::CompIllegalInterconnectUse, "a", 47, 19), nullptr)
      << "IEEE 1800-2023 6.6.8: an interconnect is only legal in an all-interconnect net_lvalue";
  EXPECT_NE(findEvent(EventType::CompIllegalInterconnectUse, "a", 52, 26), nullptr)
      << "IEEE 1800-2023 6.6.8: an interconnect is only legal in an all-interconnect net_lvalue";
}

// The signed port a of m1 is connected to the unsigned wire w4 in "m1 u1(w4);"; HLC warns about
// the signed/unsigned port connection.
TEST_F(IcErrPortDeclarationsTest, SignedPortUnsignedConnectionIsReported) {
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "w4", 58, 9), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
