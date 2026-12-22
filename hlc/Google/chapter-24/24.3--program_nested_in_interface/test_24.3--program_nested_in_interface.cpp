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

// A program nested in an interface (IEEE 1800-2023 Sec 24.3, Sec 23.4):
//
//   interface bus_if;
//     logic req;
//     program p;
//       initial req = 1'b1;
//     endprogram
//   endinterface
//
//   module top;
//     bus_if b ();
//   endmodule
//
// The source is legal: it shall compile without errors. A nested program sees the names of its
// enclosing scope (Sec 23.4), so req in p is the variable req of bus_if.
//
// Source: tests/Google/chapter-24/24.3--program_nested_in_interface.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/module.h>
#include <hldb/program.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramNestedInInterfaceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_nested_in_interface.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getInterface() {
    return hldb::findByDefName<hldb::Interface>("bus_if", m_design->getAllInterfaces());
  }

  static const hldb::Program *getNestedP() {
    const hldb::Interface *const owner = getInterface();
    return (owner == nullptr) ? nullptr : hldb::findByDefName<hldb::Program>("p", owner->getPrograms());
  }

  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::RefInstance *getInstance(std::string_view name) {
    const hldb::Module *const module = getTop();
    return (module == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, module->getRefInstances());
  }

  // The initial procedures of the program, in source order.
  template <typename T> static std::vector<const hldb::Initial *> getInitials(const T *scope) {
    std::vector<const hldb::Initial *> initials;
    if ((scope == nullptr) || (scope->getProcesses() == nullptr)) return initials;
    for (const hldb::Process *const process : *scope->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial)
        initials.emplace_back(static_cast<const hldb::Initial *>(process));
    }
    return initials;
  }
};

TEST_F(ProgramNestedInInterfaceTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramNestedInInterfaceTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 25: program p;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p"), 25, 11), nullptr) << "p at line 25";
}

TEST_F(ProgramNestedInInterfaceTest, ProgramIsNestedInTheInterface) {
  const hldb::Interface *const bus_if = getInterface();
  ASSERT_NE(bus_if, nullptr) << "interface 'bus_if' not found";
  const hldb::Program *const p = getNestedP();
  ASSERT_NE(p, nullptr) << "program 'p' shall be nested in bus_if";
  EXPECT_EQ(p->getDefName(), std::string_view("p"));
}

TEST_F(ProgramNestedInInterfaceTest, InitialAssignsTheReqOfTheInterface) {
  const hldb::Interface *const bus_if = getInterface();
  ASSERT_NE(bus_if, nullptr) << "interface 'bus_if' not found";
  const hldb::Program *const p = getNestedP();
  ASSERT_NE(p, nullptr) << "program 'p' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(p);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::Assignment *const assign = initials[0]->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("req", bus_if->getVariables()));
  const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getDecompile(), std::string_view("1'b1"));
}

TEST_F(ProgramNestedInInterfaceTest, TopInstantiatesTheInterface) {
  const hldb::RefInstance *const b = getInstance("b");
  ASSERT_NE(b, nullptr) << "instance 'b' not found";
  const hldb::InterfaceTypespec *const ts = hldb::getTypespec<hldb::InterfaceTypespec>(b);
  ASSERT_NE(ts, nullptr) << "instance 'b' shall be an instance of an interface";
  EXPECT_EQ(ts->getInterface(), getInterface());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
