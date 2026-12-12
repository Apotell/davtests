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
//   17:   initial -> e[1];
//   18:   initial ->> f[0];
//   19: endmodule
//
// IEEE 1800-2023:
//   - Sec 6.17, A.2.2.1: event is a data type; "event e[2];" declares an
//     unpacked array of two events (Sec 7.4). The VPI object model (Ch. 37)
//     represents it as a named event array, reached from its scope through
//     vpiNamedEventArray, not as a scalar named event or a variable.
//   - Sec 9.4.2: "@(e[0])" waits on one element of the array.
//   - Sec 15.5.1, A.6.5: an event trigger names a hierarchical event
//     identifier followed by a nonrange select, so "-> e[1]" triggers one
//     element (blocking, "->") and "->> f[0]" another (non-blocking, "->>").
//   - Sec 26.3: the wildcard import makes p's e visible in m, so e in lines 15
//     and 17 refers to p::e. f in lines 16 and 18 refers to m's own array.
//
// Checked:
//   - e is a named event array of package p, f a named event array of m;
//     neither is a scalar named event or a variable.
//   - The event control of each waiting initial block is a bit select whose
//     prefix refers to the array: e to p's array, f to m's array.
//   - Each trigger is an event statement, blocking for "->" and non-blocking
//     for "->>", whose event is a bit select of the array with the written
//     index; its prefix refers to the array.
//   - The file is legal: it compiles without errors.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/event_stmt.h>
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

  // The event statement of the initial block of m that triggers an element of the array named `name`.
  static const hldb::EventStmt *findTrigger(std::string_view name) {
    const hldb::Module *const module = getModule();
    if ((module == nullptr) || (module->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *process : *module->getProcesses()) {
      const hldb::Initial *const initial = any_cast<hldb::Initial>(process);
      if (initial == nullptr) continue;
      const hldb::EventStmt *const trigger = any_cast<hldb::EventStmt>(initial->getStmt());
      if (trigger == nullptr) continue;
      const hldb::BitSelect *const select = trigger->getNamedEvent<hldb::BitSelect>();
      if ((select != nullptr) && (select->getPrefix() != nullptr) && (select->getPrefix()->getName() == name)) {
        return trigger;
      }
    }
    return nullptr;
  }

  // Checks that `trigger` names element `index` of `array`, through a bit select whose prefix refers to it.
  static void checkTriggeredElement(const hldb::EventStmt *trigger, const hldb::NamedEventArray *array,
                                    std::string_view index) {
    ASSERT_NE(trigger->getNamedEvent(), nullptr);
    ASSERT_EQ(trigger->getNamedEvent()->getAnyType(), hldb::AnyType::BitSelect)
        << "A.6.5: the triggered event is an element select of the array";
    const hldb::BitSelect *const select = trigger->getNamedEvent<hldb::BitSelect>();
    const hldb::Constant *const constant = select->getIndex<hldb::Constant>();
    ASSERT_NE(constant, nullptr) << "the index is the constant written";
    EXPECT_EQ(constant->getDecompile(), index);
    const hldb::Any *const actual = hldb::getActual(select->getPrefix());
    ASSERT_NE(actual, nullptr) << "'" << array->getName() << "' is not bound";
    EXPECT_EQ(actual, static_cast<const hldb::Any *>(array));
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

// Line 17: "-> e[1]" triggers element 1 of p::e, blocking (Sec 15.5.1).
TEST_F(EventArrayTest, BlockingTriggerOfImportedArrayElement) {
  const hldb::Package *const package = getPackage();
  ASSERT_NE(package, nullptr);
  const hldb::NamedEventArray *const array =
      hldb::findByName<hldb::NamedEventArray>("e", package->getNamedEventArrays());
  ASSERT_NE(array, nullptr);
  const hldb::EventStmt *const trigger = findTrigger("e");
  ASSERT_NE(trigger, nullptr) << "Sec 15.5.1: '-> e[1];' triggers an element of e";
  EXPECT_TRUE(trigger->getBlocking()) << "'->' is the blocking trigger";
  checkTriggeredElement(trigger, array, "1");
}

// Line 18: "->> f[0]" triggers element 0 of m's f, non-blocking (Sec 15.5.1).
TEST_F(EventArrayTest, NonBlockingTriggerOfLocalArrayElement) {
  const hldb::Module *const module = getModule();
  ASSERT_NE(module, nullptr);
  const hldb::NamedEventArray *const array =
      hldb::findByName<hldb::NamedEventArray>("f", module->getNamedEventArrays());
  ASSERT_NE(array, nullptr);
  const hldb::EventStmt *const trigger = findTrigger("f");
  ASSERT_NE(trigger, nullptr) << "Sec 15.5.1: '->> f[0];' triggers an element of f";
  EXPECT_FALSE(trigger->getBlocking()) << "'->>' is the non-blocking trigger";
  checkTriggeredElement(trigger, array, "0");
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
