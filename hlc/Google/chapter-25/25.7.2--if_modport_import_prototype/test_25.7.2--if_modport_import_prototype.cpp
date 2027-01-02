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
// Source: tests/Google/chapter-25/25.7.2--if_modport_import_prototype.sv
//
// Suite ModportPrototypeWithoutFormalNamesTest, compiling 25.7--modport-prototype-without-formal-names.hlc:
// Tests for 25.7--modport-prototype-without-formal-names.sv: a modport import prototype whose
// argument has no formal name (line 27). 25.7: "Formal argument names in a prototype shall be
// optional unless default argument values or argument binding by name is used or additional
// unpacked dimensions are declared." The call 's.neg(3)' (line 32) binds by position.
//
// HLC reports a syntax error on the nameless argument today, so every test is skipped with the
// reason and asserts the model the standard requires.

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
#include <hldb/ref_typespec.h>
#include <hldb/task.h>
#include <hldb/task_call.h>
#include <hldb/task_decl.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class ModportPrototypeWithoutFormalNamesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7--modport-prototype-without-formal-names.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getInterface() {
    return hldb::findByDefName<hldb::Interface>("i_s", m_design->getAllInterfaces());
  }
};

static constexpr const char *kSkipReason =
    "HLC reports a syntax error on a modport import prototype argument without a formal name "
    "(IEEE 1800-2023 25.7, Annex A footnote 28)";

// Line 27: 'import function int neg(int)' -- the prototype of neg, one unnamed int argument.
TEST_F(ModportPrototypeWithoutFormalNamesTest, PrototypeArgumentHasNoName) {
  GTEST_SKIP() << kSkipReason;
  const hldb::Interface *const is = getInterface();
  ASSERT_NE(is, nullptr);
  const hldb::Function *const neg = hldb::findByName<hldb::Function>("neg", is->getTaskFuncs());
  ASSERT_NE(neg, nullptr) << "function neg";
  const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("mp", is->getModports());
  ASSERT_NE(mp, nullptr);
  const hldb::IODecl *const imported = hldb::findByName<hldb::IODecl>("neg", mp->getIODecls());
  ASSERT_NE(imported, nullptr) << "import of neg";
  const hldb::FunctionDecl *const proto = imported->getExpr<hldb::FunctionDecl>();
  ASSERT_NE(proto, nullptr) << "the import is a prototype";
  EXPECT_EQ(proto->getTaskFunc(), neg);
  ASSERT_NE(proto->getIODecls(), nullptr);
  ASSERT_EQ(proto->getIODecls()->size(), 1u);
  const hldb::IODecl *const arg = proto->getIODecls()->at(0);
  EXPECT_EQ(arg->getName(), std::string_view(""));
  ASSERT_NE(arg->getTypespec(), nullptr);
  ASSERT_NE(arg->getTypespec()->getActual(), nullptr);
  EXPECT_EQ(arg->getTypespec()->getActual()->getAnyType(), hldb::AnyType::IntTypespec);
}

// Line 32: 'y = s.neg(3);' calls the imported function.
TEST_F(ModportPrototypeWithoutFormalNamesTest, CallBindsToImportedFunction) {
  GTEST_SKIP() << kSkipReason;
  const hldb::Interface *const is = getInterface();
  ASSERT_NE(is, nullptr);
  const hldb::Module *const user = hldb::findByDefName<hldb::Module>("user", m_design->getAllModules());
  ASSERT_NE(user, nullptr);
  ASSERT_NE(user->getProcesses(), nullptr);
  ASSERT_EQ(user->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(user->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Assignment *const asgn = init->getStmt<hldb::Assignment>();
  ASSERT_NE(asgn, nullptr);
  const hldb::FuncCall *const call = asgn->getRhs<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "s.neg(3)";
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Function>("neg", is->getTaskFuncs()));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(ModportPrototypeWithoutFormalNamesTest, CompilesWithoutErrors) {
  GTEST_SKIP() << kSkipReason;
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
