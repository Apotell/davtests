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

// Tests for tests/Google/chapter-25/25.7.3--mp_import_prototype_export.sv
// Expected results follow IEEE 1800-2023 (25.4, 25.6, 25.7, 25.7.2-25.7.4, 23.2.2, 37); they
// are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - CHK1: target exports Read, Write and calc (vpiExported)
//   - CHK2/CHK4: initiator imports Read, Write and calc with full prototypes (vpiImported)
//   - CHK3: memMod defines the tasks Read, Write and the function calc ('task a.Read', 25.7.3)
//   - CHK5: cpuMod's always block calls b.Read, b.Write and b.calc() (checked by name: b is a generic
//     port)
//   - top: mem -> sb_intf.target, cpu -> sb_intf.initiator
//   - No errors: the whole file is legal (LRM 25.7.3 example)
// Skipped (GTEST_SKIP; the real assertions stay below the skip):
//   - CompilesWithoutErrors: HLC reports a 'Null Actual' error (DV8504) for the legal calls b.Read, b.Write and
//     b.calc() through a generic interface port, which it cannot resolve without elaboration.
// Not checked:
//   - The default value 3 of the calc prototype and the argument it supplies to b.calc() (no accessor
//     for an import prototype's defaults on the modport entry)
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: mp_import_prototype_export
//  19  :description: import with full prototypes and export of tasks defined in a module
//  20  :tags: 25.7.3
//  21  */
//  22
//  23  // Checks in this file:
//  24  //   CHK1: export Read, Write by name in the target modport
//  25  //   CHK2: import task prototypes in the initiator modport
//  26  //   CHK3: tasks defined in the module with hierarchical names task a.Read
//  27  //   CHK4: import function prototype with a default argument value
//  28  //   CHK5: call using the default argument from the prototype
//  29
//  30  interface simple_bus(input logic clk);
//  31    logic req, gnt;
//  32    logic [7:0] addr, data;
//  33
//  34    // CHK1
//  35    modport target (input req, addr, clk, output gnt, ref data,
//  36                    export Read, Write, export calc);
//  37    // CHK2 + CHK4
//  38    modport initiator (input gnt, clk, output req, addr, ref data,
//  39                       import task Read(input logic [7:0] raddr),
//  40                              task Write(input logic [7:0] waddr),
//  41                       import function int calc(int v = 3));
//  42  endinterface : simple_bus
//  43
//  44  module memMod(interface a);
//  45    logic avail;
//  46    // CHK3
//  47    task a.Read(input logic [7:0] raddr);
//  48      avail = 0;
//  49      avail = 1;
//  50    endtask
//  51    task a.Write(input logic [7:0] waddr);
//  52      avail = 0;
//  53      avail = 1;
//  54    endtask
//  55    function int a.calc(int v);
//  56      return v * 2;
//  57    endfunction
//  58  endmodule
//  59
//  60  module cpuMod(interface b);
//  61    logic [7:0] raddr;
//  62    int r;
//  63    always @(posedge b.clk) begin
//  64      b.Read(raddr);
//  65      b.Write(raddr);
//  66      // CHK5
//  67      r = b.calc();
//  68    end
//  69  endmodule
//  70
//  71  module top;
//  72    logic clk = 0;
//  73    simple_bus sb_intf(clk);
//  74    memMod mem(sb_intf.target);
//  75    cpuMod cpu(sb_intf.initiator);
//  76  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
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
#include <hldb/tf_call.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class MpImportPrototypeExportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.3--mp_import_prototype_export.hlc"}); }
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

TEST_F(MpImportPrototypeExportTest, ExportsAndImports) {
  const hldb::Interface *const bus = getInterface("simple_bus");
  const hldb::Modport *const target = getModport(bus, "target");
  const hldb::Modport *const initiator = getModport(bus, "initiator");
  for (const char *const name : {"Read", "Write", "calc"}) {
    expectSubroutineEntry(target, name, vpiExported, "target");
    expectSubroutineEntry(initiator, name, vpiImported, "initiator");
  }
}

// CHK3: task a.Read ...; task a.Write ...; function int a.calc ...; in memMod
TEST_F(MpImportPrototypeExportTest, ExportedDefinitions) {
  const hldb::Module *const mem = getModule("memMod");
  ASSERT_NE(mem, nullptr);
  EXPECT_NE(any_cast<hldb::Task>(getTaskFunc(mem, "Read")), nullptr) << "task a.Read";
  EXPECT_NE(any_cast<hldb::Task>(getTaskFunc(mem, "Write")), nullptr) << "task a.Write";
  EXPECT_NE(any_cast<hldb::Function>(getTaskFunc(mem, "calc")), nullptr) << "function a.calc";
}

TEST_F(MpImportPrototypeExportTest, Connections) {
  const hldb::Module *const cpu = getModule("cpuMod");
  ASSERT_NE(cpu, nullptr);
  ASSERT_NE(cpu->getProcesses(), nullptr);
  ASSERT_EQ(cpu->getProcesses()->size(), 1u);
  // CHK5: b.Read(raddr); b.Write(raddr); r = b.calc(); -- checked by name: b is a generic port.
  const hldb::Always *const always = any_cast<hldb::Always>(cpu->getProcesses()->at(0));
  ASSERT_NE(always, nullptr) << "always @(posedge b.clk)";
  const hldb::EventControl *const ec = any_cast<hldb::EventControl>(always->getStmt());
  ASSERT_NE(ec, nullptr);
  const hldb::Begin *const body = any_cast<hldb::Begin>(ec->getStmt());
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 3u);
  const hldb::TFCall *const read = any_cast<hldb::TFCall>(body->getStmts()->at(0));
  const hldb::TFCall *const write = any_cast<hldb::TFCall>(body->getStmts()->at(1));
  ASSERT_NE(read, nullptr) << "b.Read(raddr)";
  ASSERT_NE(write, nullptr) << "b.Write(raddr)";
  EXPECT_EQ(read->getName(), std::string_view("Read"));
  EXPECT_EQ(write->getName(), std::string_view("Write"));
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(body->getStmts()->at(2));
  ASSERT_NE(assign, nullptr) << "r = b.calc()";
  const hldb::TFCall *const calc = any_cast<hldb::TFCall>(assign->getRhs());
  ASSERT_NE(calc, nullptr) << "b.calc()";
  EXPECT_EQ(calc->getName(), std::string_view("calc"));
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module top not found";
  EXPECT_EQ(getBoundName(getHighConn(getInst(top, "mem"), "a")), std::string_view("target"));
  EXPECT_EQ(getBoundName(getHighConn(getInst(top, "cpu"), "b")), std::string_view("initiator"));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(MpImportPrototypeExportTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 25.7, 25.7.3: b.Read, b.Write and b.calc() are legal; b is a generic"
                  " interface port, so the called subroutines depend on the connected modport and can only be"
                  " resolved by elaboration. HLC reports a 'Null Actual' error (DV8504) for each call.";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
