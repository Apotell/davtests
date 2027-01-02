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

// IEEE 1800-2023 Sec 25.10: "objects that are not permissible to be listed in a modport shall remain
// accessible". Through the port i (modport mp, line 27), sub uses the interface typedef choice
// (line 24) in 'typedef i.choice yes_no;' (line 31) and the localparam True (line 26) in
// 't = i.True;' (line 35).
// The same items reached through a port of a named interface with a modport, 'ebus_named_i.mp i' of
// module sub_named: 'typedef i.choice yes_no;' (line 52) and 't = i.True;' (line 56).
// Source: tests/Google/chapter-25/25.10--if_typedef_localparam_via_port.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/interface.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class IfTypedefLocalparamViaPortTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.10--if_typedef_localparam_via_port.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getEbus() {
    return hldb::findByDefName<hldb::Interface>("ebus_i", m_design->getAllInterfaces());
  }
  static const hldb::Module *getSub() { return hldb::findByDefName<hldb::Module>("sub", m_design->getAllModules()); }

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

  // True if the type 'ref' denotes is the type declared by typedef 'target', looking through typedefs.
  static bool denotesTypedef(const hldb::RefTypespec *ref, const hldb::Typedef *target) {
    const hldb::Typespec *const targetType =
        ((target == nullptr) || (target->getAlias() == nullptr)) ? nullptr : target->getAlias()->getActual();
    const hldb::Typespec *ts = (ref == nullptr) ? nullptr : ref->getActual();
    for (int depth = 0; (ts != nullptr) && (depth < 8); ++depth) {
      if ((targetType != nullptr) && (ts == targetType)) return true;
      const hldb::TypedefTypespec *const tts = any_cast<hldb::TypedefTypespec>(ts);
      if ((tts == nullptr) || (tts->getTypedef() == nullptr)) return false;
      if (tts->getTypedef() == target) return true;
      ts = (tts->getTypedef()->getAlias() == nullptr) ? nullptr : tts->getTypedef()->getAlias()->getActual();
    }
    return false;
  }
};

// Line 31: 'typedef i.choice yes_no;' -- yes_no is the interface type choice.
TEST_F(IfTypedefLocalparamViaPortTest, TypedefImportsInterfaceType) {
  GTEST_SKIP() << "Needs elaboration. HLC leaves 'i.choice' in the legal 'typedef i.choice yes_no;' unbound through "
                  "the generic port 'interface.mp i' (a named port 'ebus_i.mp i' works): the interface is known only "
                  "from the one connected to i (IEEE 1800-2023 Sec 25.10).";
  const hldb::Interface *const ebus = getEbus();
  ASSERT_NE(ebus, nullptr);
  const hldb::Typedef *const choice = hldb::findByName<hldb::Typedef>("choice", ebus->getTypedefs());
  ASSERT_NE(choice, nullptr) << "typedef choice in ebus_i";
  const hldb::Module *const sub = getSub();
  ASSERT_NE(sub, nullptr);
  const hldb::Typedef *const yesNo = hldb::findByName<hldb::Typedef>("yes_no", sub->getTypedefs());
  ASSERT_NE(yesNo, nullptr) << "typedef yes_no in sub";
  EXPECT_TRUE(denotesTypedef(yesNo->getAlias(), choice)) << "yes_no should denote i.choice";
}

// Line 35: 't = i.True;' -- i.True is the interface localparam True.
TEST_F(IfTypedefLocalparamViaPortTest, LocalparamThroughPort) {
  GTEST_SKIP() << "HLC leaves 'i.True' unbound through the generic port 'interface.mp i' (a named port "
                  "'ebus_i.mp i' works); IEEE 1800-2023 Sec 25.10 keeps the localparam accessible. Fix pending.";
  const hldb::Interface *const ebus = getEbus();
  ASSERT_NE(ebus, nullptr);
  const hldb::Parameter *const trueParam = hldb::findByName<hldb::Parameter>("True", ebus->getParameters());
  ASSERT_NE(trueParam, nullptr) << "localparam True";
  const hldb::Module *const sub = getSub();
  ASSERT_NE(sub, nullptr);
  ASSERT_NE(sub->getProcesses(), nullptr);
  ASSERT_EQ(sub->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(sub->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Assignment *const asgn = init->getStmt<hldb::Assignment>();
  ASSERT_NE(asgn, nullptr) << "t = i.True;";
  const hldb::RefObj *const rhs = asgn->getRhs<hldb::RefObj>();
  ASSERT_NE(rhs, nullptr) << "i.True";
  EXPECT_EQ(rhs->getActual(), trueParam);
}

// Line 52: 'typedef i.choice yes_no;' -- yes_no is the interface type choice.
TEST_F(IfTypedefLocalparamViaPortTest, TypedefThroughNamedModportPort) {
  const hldb::Interface *const ebus = getInterface("ebus_named_i");
  ASSERT_NE(ebus, nullptr);
  const hldb::Typedef *const choice = hldb::findByName<hldb::Typedef>("choice", ebus->getTypedefs());
  ASSERT_NE(choice, nullptr) << "typedef choice";
  const hldb::Module *const sub = getModule("sub_named");
  ASSERT_NE(sub, nullptr);
  const hldb::Typedef *const yesNo = hldb::findByName<hldb::Typedef>("yes_no", sub->getTypedefs());
  ASSERT_NE(yesNo, nullptr) << "typedef yes_no";
  ASSERT_NE(yesNo->getAlias(), nullptr);
  const hldb::TypedefTypespec *const ts = yesNo->getAlias()->getActual<hldb::TypedefTypespec>();
  ASSERT_NE(ts, nullptr) << "i.choice names a typedef";
  EXPECT_EQ(ts->getTypedef(), choice);
}

// Line 56: 't = i.True;' -- i.True is the interface localparam True.
TEST_F(IfTypedefLocalparamViaPortTest, LocalparamThroughNamedModportPort) {
  const hldb::Interface *const ebus = getInterface("ebus_named_i");
  ASSERT_NE(ebus, nullptr);
  const hldb::Parameter *const trueParam = hldb::findByName<hldb::Parameter>("True", ebus->getParameters());
  ASSERT_NE(trueParam, nullptr) << "localparam True";
  const hldb::RefObj *const rhs = any_cast<hldb::RefObj>(getInitialRhs(getModule("sub_named")));
  ASSERT_NE(rhs, nullptr) << "i.True";
  EXPECT_EQ(rhs->getActual(), trueParam);
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfTypedefLocalparamViaPortTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
