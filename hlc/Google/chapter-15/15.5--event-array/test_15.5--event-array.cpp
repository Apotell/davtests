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

// Source under test: tests/Google/chapter-15/15.5--event-array.sv
//
//    8: package p;
//    9:   event e[2];
//   10: endpackage
//   11:
//   12: module m;
//   13:   import p::*;
//   14:   event f[2];
//   15:   initial @(e[0]);
//   16:   initial @(f[1]);
//   17: endmodule
//
// IEEE 1800-2023:
//   - Sec 6.17, A.2.2.1: event is a data type; "event e[2];" declares an
//     unpacked array of two events (Sec 7.4). The VPI object model (Ch. 37)
//     represents it as a named event array, reached from its scope through
//     vpiNamedEventArray, not as a scalar named event or a variable.
//   - Sec 9.4.2: "@(e[0])" waits on one element of the array.
//   - Sec 26.3: the wildcard import makes p's e visible in m, so e in line 15
//     refers to p::e. f in line 16 refers to m's own array.
//
// Checked:
//   - e is a named event array of package p, f a named event array of m;
//     neither is a scalar named event or a variable.
//   - The event control of each initial block is a bit select whose prefix
//     refers to the array: e to p's array, f to m's array.
//   - The file is legal: it compiles without errors.
//
// Not checked:
//   - Triggering an element ("-> e[0]", Sec 15.5.1): tested elsewhere, once
//     an event trigger on an array element is supported.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/bit_select.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_event.h>
#include <hldb/named_event_array.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <string_view>

namespace hlc {

class EventArrayTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "15.5--event-array.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPackage() {
    return (m_design == nullptr) ? nullptr : hldb::findByDefName<hldb::Package>("p", m_design->getAllPackages());
  }

  static const hldb::Module *getModule() {
    return (m_design == nullptr) ? nullptr : hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  }

  // The bit select waited on by the initial block of m whose select prefix is named `name`.
  static const hldb::BitSelect *findWaitedSelect(std::string_view name) {
    const hldb::Module *const module = getModule();
    if ((module == nullptr) || (module->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *process : *module->getProcesses()) {
      const hldb::Initial *const initial = any_cast<hldb::Initial>(process);
      if (initial == nullptr) continue;
      const hldb::EventControl *const control = any_cast<hldb::EventControl>(initial->getStmt());
      if (control == nullptr) continue;
      const hldb::BitSelect *const select = any_cast<hldb::BitSelect>(control->getCondition());
      if ((select != nullptr) && (select->getPrefix() != nullptr) && (select->getPrefix()->getName() == name)) {
        return select;
      }
    }
    return nullptr;
  }
};

TEST_F(EventArrayTest, PackageArrayIsNamedEventArray) {
  const hldb::Package *const package = getPackage();
  ASSERT_NE(package, nullptr) << "package 'p' not found";
  EXPECT_NE(hldb::findByName<hldb::NamedEventArray>("e", package->getNamedEventArrays()), nullptr)
      << "Sec 6.17, 7.4: 'event e[2];' declares an array of events";
  EXPECT_EQ(hldb::findByName<hldb::NamedEvent>("e", package->getNamedEvents()), nullptr)
      << "'e' is an array, not a scalar named event";
  EXPECT_EQ(hldb::findByName<hldb::Variable>("e", package->getVariables()), nullptr)
      << "'e' is an array of events, not a variable";
}

TEST_F(EventArrayTest, ModuleArrayIsNamedEventArray) {
  const hldb::Module *const module = getModule();
  ASSERT_NE(module, nullptr) << "module 'm' not found";
  EXPECT_NE(hldb::findByName<hldb::NamedEventArray>("f", module->getNamedEventArrays()), nullptr)
      << "Sec 6.17, 7.4: 'event f[2];' declares an array of events";
  EXPECT_EQ(hldb::findByName<hldb::NamedEvent>("f", module->getNamedEvents()), nullptr)
      << "'f' is an array, not a scalar named event";
  EXPECT_EQ(hldb::findByName<hldb::Variable>("f", module->getVariables()), nullptr)
      << "'f' is an array of events, not a variable";
}

// Line 15: e is imported from p (Sec 26.3).
TEST_F(EventArrayTest, ImportedArrayElementRefersToPackageArray) {
  const hldb::Package *const package = getPackage();
  ASSERT_NE(package, nullptr);
  const hldb::NamedEventArray *const array =
      hldb::findByName<hldb::NamedEventArray>("e", package->getNamedEventArrays());
  ASSERT_NE(array, nullptr);
  const hldb::BitSelect *const select = findWaitedSelect("e");
  ASSERT_NE(select, nullptr) << "Sec 9.4.2: '@(e[0])' waits on an element of e";
  const hldb::Any *const actual = hldb::getActual(select->getPrefix());
  ASSERT_NE(actual, nullptr) << "'e' is not bound";
  EXPECT_EQ(actual, static_cast<const hldb::Any *>(array)) << "Sec 26.3: 'e' refers to p::e";
}

// Line 16: f is m's own array.
TEST_F(EventArrayTest, LocalArrayElementRefersToModuleArray) {
  const hldb::Module *const module = getModule();
  ASSERT_NE(module, nullptr);
  const hldb::NamedEventArray *const array =
      hldb::findByName<hldb::NamedEventArray>("f", module->getNamedEventArrays());
  ASSERT_NE(array, nullptr);
  const hldb::BitSelect *const select = findWaitedSelect("f");
  ASSERT_NE(select, nullptr) << "Sec 9.4.2: '@(f[1])' waits on an element of f";
  const hldb::Any *const actual = hldb::getActual(select->getPrefix());
  ASSERT_NE(actual, nullptr) << "'f' is not bound";
  EXPECT_EQ(actual, static_cast<const hldb::Any *>(array)) << "'f' refers to the array declared in m";
}

TEST_F(EventArrayTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
