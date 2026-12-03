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

// IEEE 1800-2023 Sec 25.7 / 25.7.1: subroutines - functions as well as tasks - can be defined
// within an interface and called by a connected module relative to the interface port. memMod
// calls the interface function parity in a continuous assignment (line 32).
// Source: tests/Google/chapter-25/ch25_suite2/25.7.1--if_function_in_interface.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class IfFunctionInInterfaceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.1--if_function_in_interface.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getBus() {
    return hldb::findByDefName<hldb::Interface>("simple_bus", m_design->getAllInterfaces());
  }
  static const hldb::Function *getParity() {
    const hldb::Interface *const bus = getBus();
    return (bus == nullptr) ? nullptr : hldb::findByName<hldb::Function>("parity", bus->getTaskFuncs());
  }
  static const hldb::Module *getMem() { return hldb::findByDefName<hldb::Module>("memMod", m_design->getAllModules()); }
  // "assign p = a.parity(a.data);"
  static const hldb::ContAssign *getAssign() {
    const hldb::Module *const mem = getMem();
    if ((mem == nullptr) || (mem->getContAssigns() == nullptr) || (mem->getContAssigns()->size() != 1)) return nullptr;
    return mem->getContAssigns()->at(0);
  }
};

TEST_F(IfFunctionInInterfaceTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(IfFunctionInInterfaceTest, InterfaceDefinesFunctionParity) {
  // Lines 25-27: "function logic parity(input logic [7:0] d); ... endfunction : parity"
  const hldb::Function *const f = getParity();
  ASSERT_NE(f, nullptr);
  ASSERT_NE(f->getIODecls(), nullptr);
  ASSERT_EQ(f->getIODecls()->size(), 1u);
  EXPECT_EQ(f->getIODecls()->at(0)->getName(), std::string_view("d"));
  EXPECT_EQ(f->getIODecls()->at(0)->getDirection(), vpiInput);
}

TEST_F(IfFunctionInInterfaceTest, AssignTargetIsMemModP) {
  // Line 32: the left-hand side p is the variable of memMod (line 31).
  const hldb::ContAssign *const ca = getAssign();
  ASSERT_NE(ca, nullptr);
  const hldb::RefObj *const lhs = ca->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("p", getMem()->getVariables());
  ASSERT_NE(expected, nullptr);
  EXPECT_EQ(lhs->getActual(), expected);
}

TEST_F(IfFunctionInInterfaceTest, RhsCallsInterfaceFunctionParity) {
  // Line 32: "a.parity(...)" is a function call to the parity function of simple_bus.
  const hldb::ContAssign *const ca = getAssign();
  ASSERT_NE(ca, nullptr);
  const hldb::MethodFuncCall *const call = ca->getRhs<hldb::MethodFuncCall>();
  ASSERT_NE(call, nullptr) << "line 32 right-hand side is not a function call";
  EXPECT_EQ(call->getName(), std::string_view("parity"));
  ASSERT_NE(getParity(), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getParity());
}

TEST_F(IfFunctionInInterfaceTest, CallArgumentIsInterfaceData) {
  // Line 32: the actual argument "a.data" refers to the data variable of simple_bus (line 24).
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
