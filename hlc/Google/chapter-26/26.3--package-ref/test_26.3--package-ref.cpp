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

// Test for tests/Google/chapter-26/26.3--package-ref.sv (tags: 26.3)
//
//   17: package mypkg;
//   18:
//   19: function int add(int a, b);
//   20:   return a + b;
//   21: endfunction
//   22:
//   23: endpackage : mypkg
//   24:
//   25: module top();
//   26:
//   27: initial $display(":assert: (%d == 4)", mypkg::add(1, 3));
//   28:
//   29: endmodule
//
// IEEE 1800-2023:
//   - Sec 26.3: "mypkg::add" references the function add of package mypkg
//     with the class scope resolution operator; no import is needed (and
//     none is written).
//   - Sec 13.4 / 13.5: "add(1, 3)" is a call of that function in an
//     expression, with the actual arguments 1 and 3 bound by position to the
//     formals a and b.
//   - Sec 21.2.1: "$display(...)" is a system task call with two arguments,
//     the format string and the function call.
//   - Sec 23.3.1: top is the only top-level module; the package is used by it.
//
// Checked:
//   - no error is reported;
//   - the package mypkg and its function add;
//   - top has one initial process whose statement is $display with two
//     arguments, the second being a call of mypkg's add, qualified by mypkg,
//     with the arguments 1 and 3 in order;
//   - top imports nothing;
//   - top is the only top-level module, and mypkg is reachable from it.
//
// Not checked: the value 4 the call returns at run time (a simulation fact).

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>

#include <string_view>

namespace hlc {

class PackageRefTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--package-ref.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPackage() {
    return hldb::findByDefName<hldb::Package>("mypkg", m_design->getAllPackages());
  }

  static const hldb::Function *getAdd() {
    const hldb::Package *const pkg = getPackage();
    if (pkg == nullptr) return nullptr;
    return hldb::findByName<hldb::Function>("add", pkg->getTaskFuncs());
  }

  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // The statement of top's only initial process (line 27).
  static const hldb::SysTaskCall *getDisplay() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *top->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial) return any_cast<hldb::SysTaskCall>(process->getStmt());
    }
    return nullptr;
  }

  // "mypkg::add(1, 3)", the second argument of $display.
  static const hldb::FuncCall *getAddCall() {
    const hldb::SysTaskCall *const display = getDisplay();
    if ((display == nullptr) || (display->getArguments() == nullptr) || (display->getArguments()->size() != 2)) {
      return nullptr;
    }
    return any_cast<hldb::FuncCall>(display->getArguments()->at(1)->getHighConn());
  }
};

TEST_F(PackageRefTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Lines 17-23.
TEST_F(PackageRefTest, PackageDeclaresFunctionAdd) {
  const hldb::Package *const pkg = getPackage();
  ASSERT_NE(pkg, nullptr);
  EXPECT_EQ(pkg->getEndLabel(), std::string_view("mypkg"));
  EXPECT_NE(getAdd(), nullptr);
}

// Line 27: one initial process running $display with two arguments.
TEST_F(PackageRefTest, InitialDisplaysTwoArguments) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  EXPECT_EQ(top->getProcesses()->size(), 1u);
  const hldb::SysTaskCall *const display = getDisplay();
  ASSERT_NE(display, nullptr) << "the initial statement should be a system task call";
  EXPECT_EQ(display->getName(), std::string_view("$display"));
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 2u);
  const hldb::Constant *const format = any_cast<hldb::Constant>(display->getArguments()->at(0)->getHighConn());
  ASSERT_NE(format, nullptr) << "the first argument should be the format string";
  EXPECT_EQ(format->getDecompile(), std::string_view("\":assert: (%d == 4)\""));
}

// Line 27: "mypkg::add" calls the function add of package mypkg (Sec 26.3).
TEST_F(PackageRefTest, CallResolvesToPackageFunction) {
  const hldb::FuncCall *const call = getAddCall();
  ASSERT_NE(call, nullptr) << "the second $display argument should be a function call";
  EXPECT_EQ(call->getName(), std::string_view("add"));
  const hldb::Function *const add = getAdd();
  ASSERT_NE(add, nullptr);
  EXPECT_EQ(call->getTaskFunc(), add);
}

// Line 27: the call is qualified by the package mypkg.
TEST_F(PackageRefTest, CallIsQualifiedByPackage) {
  const hldb::FuncCall *const call = getAddCall();
  ASSERT_NE(call, nullptr);
  const hldb::RefObj *const qualifier = any_cast<hldb::RefObj>(call->getNameQualifier());
  ASSERT_NE(qualifier, nullptr) << "the call should carry its 'mypkg::' qualifier";
  EXPECT_EQ(qualifier->getName(), std::string_view("mypkg"));
  const hldb::Package *const pkg = getPackage();
  ASSERT_NE(pkg, nullptr);
  EXPECT_EQ(qualifier->getActual(), pkg);
}

// Line 27: "add(1, 3)" -- the actual arguments 1 and 3, in order.
TEST_F(PackageRefTest, CallPassesOneAndThree) {
  const hldb::FuncCall *const call = getAddCall();
  ASSERT_NE(call, nullptr);
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 2u);
  const std::string_view expected[2] = {"1", "3"};
  for (size_t i = 0; i < 2; ++i) {
    const hldb::Constant *const value = any_cast<hldb::Constant>(call->getArguments()->at(i)->getHighConn());
    ASSERT_NE(value, nullptr) << "argument " << i << " should be a constant";
    EXPECT_EQ(value->getDecompile(), expected[i]);
  }
}

// Sec 26.3: a scope-resolved reference needs no import, and none is written.
TEST_F(PackageRefTest, TopImportsNothing) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE((top->getPackageImports() == nullptr) || top->getPackageImports()->empty());
}

// Sec 23.3.1: top is the only top-level module, and it uses mypkg.
TEST_F(PackageRefTest, TopIsTheOnlyTopLevelAndUsesPackage) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(isTopLevel(top));
  EXPECT_EQ(getTopLevelCount(), 1u);
  EXPECT_TRUE(isReachable(getPackage())) << "top references mypkg::add";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
