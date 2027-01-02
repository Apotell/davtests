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

// IEEE 1800-2023 Sec 25.7 / 25.7.2: in a modport, import can use a subroutine prototype instead of
// just the identifier. Modport initiator imports "task initiatorRead(input logic [7:0] raddr)"
// (line 26); the prototype matches the task defined in the interface (line 27), and cpuMod,
// connected through the modport, calls it (line 35).
// 25.7: the default argument values of a prototype and of the declaration "need not be the same".
// The modport mp of i_sub imports add with the default 7 for b (line 49) where the declaration
// gives 2 (line 46), and module user calls it without that argument (line 54).
// Source: tests/Google/chapter-25/25.7.2--if_modport_import_prototype.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/function_decl.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/initial.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/task.h>
#include <hldb/task_call.h>
#include <hldb/task_decl.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class IfModportImportPrototypeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.2--if_modport_import_prototype.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getBus() {
    return hldb::findByDefName<hldb::Interface>("simple_bus", m_design->getAllInterfaces());
  }
  static const hldb::Task *getTask() {
    const hldb::Interface *const bus = getBus();
    return (bus == nullptr) ? nullptr : hldb::findByName<hldb::Task>("initiatorRead", bus->getTaskFuncs());
  }
  // The "import task initiatorRead(...)" item of modport initiator.
  static const hldb::IODecl *getImport() {
    const hldb::Interface *const bus = getBus();
    if (bus == nullptr) return nullptr;
    const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("initiator", bus->getModports());
    return (mp == nullptr) ? nullptr : hldb::findByName<hldb::IODecl>("initiatorRead", mp->getIODecls());
  }
  // The call statement of "always @(posedge b.clk) b.initiatorRead(raddr);".
  static const hldb::TaskCall *getCall() {
    const hldb::Module *const cpu = hldb::findByDefName<hldb::Module>("cpuMod", m_design->getAllModules());
    if ((cpu == nullptr) || (cpu->getProcesses() == nullptr) || (cpu->getProcesses()->size() != 1)) return nullptr;
    const hldb::Always *const al = any_cast<hldb::Always>(cpu->getProcesses()->at(0));
    if (al == nullptr) return nullptr;
    const hldb::EventControl *const ec = al->getStmt<hldb::EventControl>();
    return (ec == nullptr) ? nullptr : any_cast<hldb::TaskCall>(ec->getStmt());
  }
  static const hldb::Interface *getInterface(std::string_view name) {
    return hldb::findByDefName<hldb::Interface>(name, m_design->getAllInterfaces());
  }
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  // The right-hand side of the assignment of the only initial procedure of 'module'.
  static const hldb::Any *getInitialRhs(const hldb::Module *module) {
    if ((module == nullptr) || (module->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Any *process : *module->getProcesses()) {
      const hldb::Initial *const init = any_cast<hldb::Initial>(process);
      if (init == nullptr) continue;
      const hldb::Assignment *const asgn = init->getStmt<hldb::Assignment>();
      return (asgn == nullptr) ? nullptr : asgn->getRhs();
    }
    return nullptr;
  }
};

TEST_F(IfModportImportPrototypeTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(IfModportImportPrototypeTest, InitiatorImportsInitiatorRead) {
  // Line 26: "import task initiatorRead(...)" is an import item of modport initiator.
  const hldb::IODecl *const io = getImport();
  ASSERT_NE(io, nullptr);
  EXPECT_EQ(io->getImportExport(), vpiImported);
}

TEST_F(IfModportImportPrototypeTest, ImportIsTaskPrototypeWithInputRaddr) {
  // Line 26: the prototype declares one argument, "input logic [7:0] raddr".
  const hldb::IODecl *const io = getImport();
  ASSERT_NE(io, nullptr);
  const hldb::TaskDecl *const proto = io->getExpr<hldb::TaskDecl>();
  ASSERT_NE(proto, nullptr) << "the import is not a task prototype";
  ASSERT_NE(proto->getIODecls(), nullptr);
  ASSERT_EQ(proto->getIODecls()->size(), 1u);
  const hldb::IODecl *const arg = proto->getIODecls()->at(0);
  EXPECT_EQ(arg->getName(), std::string_view("raddr"));
  EXPECT_EQ(arg->getDirection(), vpiInput);
}

TEST_F(IfModportImportPrototypeTest, PrototypeRefersToInterfaceTask) {
  // Lines 26-27: the prototype declares the task that the interface defines.
  const hldb::IODecl *const io = getImport();
  ASSERT_NE(io, nullptr);
  const hldb::TaskDecl *const proto = io->getExpr<hldb::TaskDecl>();
  ASSERT_NE(proto, nullptr);
  ASSERT_NE(getTask(), nullptr);
  EXPECT_EQ(proto->getTaskFunc(), getTask());
}

TEST_F(IfModportImportPrototypeTest, CpuModCallsImportedTask) {
  // Line 35: "b.initiatorRead(raddr);" calls the interface task of lines 27-29.
  const hldb::TaskCall *const call = getCall();
  ASSERT_NE(call, nullptr) << "line 35 is not a task call";
  EXPECT_EQ(call->getName(), std::string_view("initiatorRead"));
  ASSERT_NE(getTask(), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getTask());
}

// Line 49: the prototype of add gives b the default 7, the declaration (line 46) gives 2.
TEST_F(IfModportImportPrototypeTest, PrototypeDefaultDiffersFromDeclaration) {
  const hldb::Interface *const isub = getInterface("i_sub");
  ASSERT_NE(isub, nullptr);
  const hldb::Function *const add = hldb::findByName<hldb::Function>("add", isub->getTaskFuncs());
  ASSERT_NE(add, nullptr) << "function add";
  const hldb::IODecl *const declB = hldb::findByName<hldb::IODecl>("b", add->getIODecls());
  ASSERT_NE(declB, nullptr);
  const hldb::Constant *const declDefault = declB->getExpr<hldb::Constant>();
  ASSERT_NE(declDefault, nullptr) << "default of b in the declaration";
  EXPECT_EQ(declDefault->getDecompile(), std::string_view("2"));

  const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("mp", isub->getModports());
  ASSERT_NE(mp, nullptr);
  const hldb::IODecl *const imported = hldb::findByName<hldb::IODecl>("add", mp->getIODecls());
  ASSERT_NE(imported, nullptr) << "import of add";
  EXPECT_EQ(imported->getImportExport(), vpiImported);
  const hldb::FunctionDecl *const proto = imported->getExpr<hldb::FunctionDecl>();
  ASSERT_NE(proto, nullptr) << "the import is a full prototype";
  EXPECT_EQ(proto->getTaskFunc(), add);
  const hldb::IODecl *const protoB = hldb::findByName<hldb::IODecl>("b", proto->getIODecls());
  ASSERT_NE(protoB, nullptr);
  const hldb::Constant *const protoDefault = protoB->getExpr<hldb::Constant>();
  ASSERT_NE(protoDefault, nullptr) << "default of b in the prototype";
  EXPECT_EQ(protoDefault->getDecompile(), std::string_view("7"));
}

// Line 54: 'x = s.add(1);' -- b is omitted, its default comes from the prototype.
TEST_F(IfModportImportPrototypeTest, CallOmitsDefaultedArgument) {
  const hldb::Interface *const isub = getInterface("i_sub");
  ASSERT_NE(isub, nullptr);
  const hldb::FuncCall *const call = any_cast<hldb::FuncCall>(getInitialRhs(getModule("user")));
  ASSERT_NE(call, nullptr) << "s.add(1)";
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Function>("add", isub->getTaskFuncs()));
  ASSERT_NE(call->getArguments(), nullptr);
  EXPECT_EQ(call->getArguments()->size(), 1u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
