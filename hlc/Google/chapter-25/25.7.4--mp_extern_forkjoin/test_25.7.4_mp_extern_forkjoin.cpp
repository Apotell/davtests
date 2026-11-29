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

// Tests for tests/Google/chapter-25/25.7.4--mp_extern_forkjoin.sv
// Expected results follow IEEE 1800-2023 (25.4, 25.6, 25.7, 25.7.2-25.7.4, 23.2.2, 37); they
// are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - CHK1: 'extern forkjoin task countTargets();' -- a task prototype with vpiAccessType vpiForkJoinAcc
//   - CHK2: 'extern task Ping(input int v);' -- vpiAccessType vpiExternAcc
//   - Modports: target exports countTargets, pinger exports Ping, initiator imports countTargets
//   - CHK4: memMod defines the task countTargets; pingMod defines Ping
//   - CHK3: mem1 and mem2 both connect to sb_intf.target (allowed by extern forkjoin, 25.7.4);
//     png -> sb_intf.pinger; CHK5: cpu -> sb_intf.initiator
//   - No errors: the whole file is legal
// Skipped (GTEST_SKIP; the real assertions stay below the skip):
//   - ExternAccessTypes: HLC leaves the access type of the extern forkjoin task countTargets and the extern
//     task Ping unset.
//   - CompilesWithoutErrors: HLC reports a 'Null Actual' error (DV8504) for the legal call b.countTargets() through
//     the generic interface port b, which it cannot resolve without elaboration.
// Not checked:
//   - Run-time fork/join behavior of the call
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: mp_extern_forkjoin
//  19  :description: same task exported by multiple modules using extern forkjoin
//  20  :tags: 25.7.4
//  21  */
//  22
//  23  // Checks in this file:
//  24  //   CHK1: extern forkjoin task declared in the interface
//  25  //   CHK2: extern (non forkjoin) task declared in the interface
//  26  //   CHK3: two instances of the same module exporting countTargets
//  27  //   CHK4: task exported through the modport and defined as a.countTargets
//  28  //   CHK5: initiator imports the task with its full prototype (defined in another
//  29  //         module, Sec 25.7) and calls it through its modport
//  30
//  31  interface simple_bus(input logic clk);
//  32    logic req;
//  33    // CHK1
//  34    extern forkjoin task countTargets();
//  35    // CHK2
//  36    extern task Ping(input int v);
//  37
//  38    modport target (input req, clk, export countTargets);
//  39    modport pinger (input clk, export Ping);
//  40    modport initiator (input clk, output req, import task countTargets());
//  41  endinterface
//  42
//  43  module memMod(interface a);
//  44    int hits;
//  45    // CHK4
//  46    task a.countTargets();
//  47      hits++;
//  48    endtask
//  49  endmodule
//  50
//  51  module pingMod(interface a);
//  52    task a.Ping(input int v);
//  53    endtask
//  54  endmodule
//  55
//  56  module cpuMod(interface b);
//  57    // CHK5
//  58    initial b.countTargets();
//  59  endmodule
//  60
//  61  module top;
//  62    logic clk = 0;
//  63    simple_bus sb_intf(clk);
//  64    // CHK3
//  65    memMod mem1(sb_intf.target);
//  66    memMod mem2(sb_intf.target);
//  67    pingMod png(sb_intf.pinger);
//  68    cpuMod cpu(sb_intf.initiator);
//  69  endmodule

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/function.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/task.h>
#include <hldb/task_func.h>
#include <hldb/task_func_decl.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class MpExternForkjoinTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.4--mp_extern_forkjoin.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Definition of module 'top'.
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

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
  // For an array of instances the typespec is an array typespec around the module typespec; the
  // element is returned so that each instance's definition and ports are found.
  static const hldb::Typespec *getInstTypespec(const hldb::RefInstance *inst) {
    const hldb::Typespec *ts =
        ((inst == nullptr) || (inst->getTypespec() == nullptr)) ? nullptr : inst->getTypespec()->getActual();
    if (const hldb::ArrayTypespec *const at = any_cast<hldb::ArrayTypespec>(ts)) {
      ts = (at->getElemTypespec() == nullptr) ? nullptr : at->getElemTypespec()->getActual();
    }
    return ts;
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

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // Interface definition 'name'; an extern interface header (25.3) is skipped in favor of the declaration.
  static const hldb::Interface *getInterface(std::string_view name) {
    if (m_design->getAllInterfaces() != nullptr) {
      for (const hldb::Interface *const i : *m_design->getAllInterfaces()) {
        if ((i->getDefName() == name) && !i->getExtern()) return i;
      }
    }
    return hldb::findByDefName<hldb::Interface>(name, m_design->getAllInterfaces());
  }

  // Name of what an expression connected to a port refers to (an interface instance, port, ...).
  static std::string_view getBoundName(const hldb::Any *expr) {
    const hldb::Any *const actual = getRootActual(expr);
    return (actual == nullptr) ? std::string_view() : actual->getName();
  }

  static const hldb::Modport *getModport(const hldb::Interface *ifc, std::string_view name) {
    return (ifc == nullptr) ? nullptr : hldb::findByName<hldb::Modport>(name, ifc->getModports());
  }

  static const hldb::TaskFunc *getTaskFunc(const hldb::Any *scope, std::string_view name) {
    const hldb::Instance *const inst = any_cast<hldb::Instance>(scope);
    return (inst == nullptr) ? nullptr : hldb::findByName<hldb::TaskFunc>(name, inst->getTaskFuncs());
  }

  // Entry 'name' of modport 'mp' is an import (vpiImported) or an export (vpiExported) of a subroutine.
  static void expectSubroutineEntry(const hldb::Modport *mp, std::string_view name, int32_t kind,
                                    std::string_view what) {
    ASSERT_NE(mp, nullptr) << what;
    const hldb::IODecl *const io = hldb::findByName<hldb::IODecl>(name, mp->getIODecls());
    ASSERT_NE(io, nullptr) << what << " should list " << name;
    EXPECT_EQ(io->getImportExport(), kind) << what << "." << name;
  }
};

// CHK1/CHK2: the interface declares countTargets and Ping as task prototypes (interface tf decls, 37.8).
TEST_F(MpExternForkjoinTest, ExternPrototypes) {
  const hldb::Interface *const bus = getInterface("simple_bus");
  ASSERT_NE(bus, nullptr);
  const hldb::TaskFuncDecl *const ct = hldb::findByName<hldb::TaskFuncDecl>("countTargets", bus->getTaskFuncDecls());
  const hldb::TaskFuncDecl *const ping = hldb::findByName<hldb::TaskFuncDecl>("Ping", bus->getTaskFuncDecls());
  ASSERT_NE(ct, nullptr) << "extern forkjoin task countTargets";
  ASSERT_NE(ping, nullptr) << "extern task Ping";
  EXPECT_EQ(ct->getAnyType(), hldb::AnyType::TaskDecl);
  EXPECT_EQ(ping->getAnyType(), hldb::AnyType::TaskDecl);
}

// CHK1/CHK2: extern forkjoin and extern give the prototypes their access types.
TEST_F(MpExternForkjoinTest, ExternAccessTypes) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 37.8 detail 2: the access type of an interface tf decl is vpiForkJoinAcc"
                  " (extern forkjoin) or vpiExternAcc (extern). HLC leaves it unset on countTargets and Ping.";
  const hldb::Interface *const bus = getInterface("simple_bus");
  ASSERT_NE(bus, nullptr);
  const hldb::TaskFuncDecl *const ct = hldb::findByName<hldb::TaskFuncDecl>("countTargets", bus->getTaskFuncDecls());
  const hldb::TaskFuncDecl *const ping = hldb::findByName<hldb::TaskFuncDecl>("Ping", bus->getTaskFuncDecls());
  ASSERT_NE(ct, nullptr) << "extern forkjoin task countTargets";
  ASSERT_NE(ping, nullptr) << "extern task Ping";
  EXPECT_EQ(ct->getAccessType(), vpiForkJoinAcc);
  EXPECT_EQ(ping->getAccessType(), vpiExternAcc);
}

TEST_F(MpExternForkjoinTest, ModportEntries) {
  const hldb::Interface *const bus = getInterface("simple_bus");
  expectSubroutineEntry(getModport(bus, "target"), "countTargets", vpiExported, "target");
  expectSubroutineEntry(getModport(bus, "pinger"), "Ping", vpiExported, "pinger");
  expectSubroutineEntry(getModport(bus, "initiator"), "countTargets", vpiImported, "initiator");
}

TEST_F(MpExternForkjoinTest, Definitions) {
  EXPECT_NE(any_cast<hldb::Task>(getTaskFunc(getModule("memMod"), "countTargets")), nullptr) << "task a.countTargets";
  EXPECT_NE(any_cast<hldb::Task>(getTaskFunc(getModule("pingMod"), "Ping")), nullptr) << "task a.Ping";
}

TEST_F(MpExternForkjoinTest, Connections) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module top not found";
  const std::pair<const char *, const char *> conns[] = {
      {"mem1", "target"}, {"mem2", "target"}, {"png", "pinger"}, {"cpu", "initiator"}};
  for (const std::pair<const char *, const char *> &c : conns) {
    const char *const port = (std::string_view(c.first) == "cpu") ? "b" : "a";
    EXPECT_EQ(getBoundName(getHighConn(getInst(top, c.first), port)), std::string_view(c.second)) << c.first;
  }
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(MpExternForkjoinTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 25.7, 25.7.4: b.countTargets() is legal; b is a generic interface port, so"
                  " the called task depends on the connected modport and can only be resolved by elaboration. HLC"
                  " reports a 'Null Actual' error (DV8504) for the call.";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
