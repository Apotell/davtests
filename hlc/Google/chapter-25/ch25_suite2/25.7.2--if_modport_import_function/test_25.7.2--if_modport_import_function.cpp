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

// IEEE 1800-2023 Sec 25.7 / 25.7.2: a modport imports subroutines - functions as well as tasks -
// and can name them by identifier only. Modport target imports the interface function parity
// (line 25), and memMod, connected through that modport, calls it (line 33).
// Source: tests/Google/chapter-25/ch25_suite2/25.7.2--if_modport_import_function.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/method_func_call.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <string_view>

namespace hlc {

class IfModportImportFunctionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.2--if_modport_import_function.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getBus() {
    return hldb::findByDefName<hldb::Interface>("simple_bus", m_design->getAllInterfaces());
  }
  static const hldb::Function *getParity() {
    const hldb::Interface *const bus = getBus();
    return (bus == nullptr) ? nullptr : hldb::findByName<hldb::Function>("parity", bus->getTaskFuncs());
  }
  static const hldb::Modport *getTarget() {
    const hldb::Interface *const bus = getBus();
    return (bus == nullptr) ? nullptr : hldb::findByName<hldb::Modport>("target", bus->getModports());
  }
  // "assign p = a.parity(a.data);"
  static const hldb::ContAssign *getAssign() {
    const hldb::Module *const mem = hldb::findByDefName<hldb::Module>("memMod", m_design->getAllModules());
    if ((mem == nullptr) || (mem->getContAssigns() == nullptr) || (mem->getContAssigns()->size() != 1)) return nullptr;
    return mem->getContAssigns()->at(0);
  }
};

TEST_F(IfModportImportFunctionTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(IfModportImportFunctionTest, TargetImportsParity) {
  // Line 25: "import parity" is an import item of modport target.
  ASSERT_NE(getTarget(), nullptr);
  const hldb::IODecl *const io = hldb::findByName<hldb::IODecl>("parity", getTarget()->getIODecls());
  ASSERT_NE(io, nullptr);
  EXPECT_EQ(io->getImportExport(), vpiImported);
}

TEST_F(IfModportImportFunctionTest, TargetListsDataAsInput) {
  // Line 25: "input data" -- the simple port next to the import keeps its own direction.
  ASSERT_NE(getTarget(), nullptr);
  const hldb::IODecl *const io = hldb::findByName<hldb::IODecl>("data", getTarget()->getIODecls());
  ASSERT_NE(io, nullptr);
  EXPECT_EQ(io->getDirection(), vpiInput);
}

TEST_F(IfModportImportFunctionTest, MemModCallsImportedParity) {
  // Line 33: "a.parity(a.data)" is a function call to the interface function of lines 26-28.
  const hldb::ContAssign *const ca = getAssign();
  ASSERT_NE(ca, nullptr);
  const hldb::MethodFuncCall *const call = ca->getRhs<hldb::MethodFuncCall>();
  ASSERT_NE(call, nullptr) << "line 33 right-hand side is not a function call";
  EXPECT_EQ(call->getName(), std::string_view("parity"));
  ASSERT_NE(getParity(), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getParity());
}

TEST_F(IfModportImportFunctionTest, CallArgumentIsInterfaceData) {
  // Line 33: the actual argument "a.data" refers to the data variable of simple_bus (line 24).
  const hldb::ContAssign *const ca = getAssign();
  ASSERT_NE(ca, nullptr);
  const hldb::MethodFuncCall *const call = ca->getRhs<hldb::MethodFuncCall>();
  ASSERT_NE(call, nullptr);
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::RefObj *const arg = call->getArguments()->at(0)->getHighConn<hldb::RefObj>();
  ASSERT_NE(arg, nullptr);
  ASSERT_NE(getBus(), nullptr);
  const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("data", getBus()->getVariables());
  ASSERT_NE(expected, nullptr);
  EXPECT_EQ(arg->getActual(), expected);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
