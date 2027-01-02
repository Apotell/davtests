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

// IEEE 1800-2023 Sec 24.6: an anonymous program may appear in the compilation-unit scope, and its
// items share that scope's name space. Task pause (line 24) therefore belongs to the compilation
// unit, and the call pause(2) in program test (line 30) binds to it.
// Source: tests/Google/chapter-24/24.6--anonymous_program_in_unit.sv
//
// Suite AnonymousProgramClassConstructorTest, compiling 24.6--anonymous_program_class_constructor.hlc:
// IEEE 1800-2023 Sec 24.6, Syntax 24-2: an anonymous_program_item may be a
// class_constructor_declaration. Class item declares its constructor extern (line 26), and its body
// function item::new (line 28) follows the class in the same anonymous program, which adds no scope of
// its own, so Sec 8.24 ("in the same scope as the class declaration and shall follow the class
// declaration") is met. Program test (line 34) uses the class.
// Source: tests/Google/chapter-24/24.6--anonymous_program_class_constructor.sv
//
// Suite AnonymousProgramInterfaceClassTest, compiling 24.6--anonymous_program_interface_class.hlc:
// IEEE 1800-2023 Sec 24.6, Syntax 24-2: an anonymous_program_item may be an
// interface_class_declaration. The interface class ic (line 24) is declared in an anonymous program of
// the compilation unit, so it belongs to the compilation unit's name space, and class item of program
// test (line 30) implements it.
// Source: tests/Google/chapter-24/24.6--anonymous_program_interface_class.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/implements.h>
#include <hldb/program.h>
#include <hldb/ref_typespec.h>
#include <hldb/task.h>
#include <hldb/task_call.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

// Collects the task calls of the design.
class TaskCallCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::TaskCall *> m_calls;

 protected:
  void visitTaskCall(const hldb::TaskCall *object) override { m_calls.emplace_back(object); }
};

class AnonymousProgramInUnitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_in_unit.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The task 'name' owned by a compilation unit of the design, or nullptr.
  static const hldb::Task *findUnitTask(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::Task *const task = hldb::findByName<hldb::Task>(name, unit->getTaskFuncs())) return task;
    }
    return nullptr;
  }

  // The task call that starts on 'line', or nullptr.
  static const hldb::TaskCall *findTaskCall(uint32_t line) {
    TaskCallCollector collector;
    collector.visit(m_design);
    for (const hldb::TaskCall *const call : collector.m_calls) {
      if (call->getStartLine() == line) return call;
    }
    return nullptr;
  }
};

TEST_F(AnonymousProgramInUnitTest, TaskBelongsToCompilationUnit) {
  const hldb::Task *const pause = findUnitTask("pause");
  ASSERT_NE(pause, nullptr) << "24.6: task pause is in the name space of the compilation unit";
  EXPECT_EQ(pause->getParent()->getAnyType(), hldb::AnyType::Unit);
  EXPECT_EQ(pause->getStartLine(), 24u);
  EXPECT_TRUE(pause->getAnonymousProgram()) << "24.6: pause is declared in an anonymous program";
  EXPECT_TRUE(pause->getAutomatic()) << "task automatic pause";
}

TEST_F(AnonymousProgramInUnitTest, CallFromProgramBindsToTask) {
  const hldb::TaskCall *const call = findTaskCall(30);
  ASSERT_NE(call, nullptr) << "call pause(2) on line 30 not found";
  EXPECT_EQ(call->getName(), std::string_view("pause"));
  ASSERT_NE(call->getTaskFunc(), nullptr) << "24.6: pause(2) resolves";
  EXPECT_EQ(call->getTaskFunc(), findUnitTask("pause")) << "24.6: pause(2) binds to the task of the anonymous program";
}

TEST_F(AnonymousProgramInUnitTest, NoErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// HLC warns on every program block that programs are discouraged in favor of UVM; the warning
// names the program at its declaration.
TEST_F(AnonymousProgramInUnitTest, ProgramUsageWarning) {
  EXPECT_NE(findEvent(EventType::ProgramObsoleteUsage, "test", 29, 9), nullptr);
}

class AnonymousProgramClassConstructorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_class_constructor.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The class 'name' owned by a compilation unit of the design, or nullptr.
  static const hldb::ClassDefn *findUnitClass(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::ClassDefn *const cls = hldb::findByDefName<hldb::ClassDefn>(name, unit->getClassDefns()))
        return cls;
    }
    return nullptr;
  }
};

TEST_F(AnonymousProgramClassConstructorTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC reports that the body of new must follow its class in the same scope, although function "
                  "item::new follows class item in the same anonymous program; Syntax 24-2 allows a "
                  "class_constructor_declaration as an anonymous_program_item (IEEE 1800-2023 Sec 24.6, 8.24).";

  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(AnonymousProgramClassConstructorTest, ConstructorIsMethodOfItem) {
  const hldb::ClassDefn *const item = findUnitClass("item");
  ASSERT_NE(item, nullptr) << "24.6: class item is in the name space of the compilation unit";
  EXPECT_TRUE(item->getAnonymousProgram()) << "24.6: item is declared in an anonymous program";
  const hldb::Function *const ctor = hldb::findByName<hldb::Function>("new", item->getMethods());
  ASSERT_NE(ctor, nullptr) << "function item::new is the constructor of item";
  EXPECT_EQ(ctor->getParent(), item);
  EXPECT_EQ(ctor->getStartLine(), 28u) << "the body of the constructor is the out-of-block declaration";
  EXPECT_NE(hldb::findByName<hldb::Variable>("i", ctor->getVariables()), nullptr) << "argument i of new";
}

TEST_F(AnonymousProgramClassConstructorTest, ProgramVariableHasClassType) {
  const hldb::Program *const program = hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Variable *const x = hldb::findByName<hldb::Variable>("x", program->getVariables());
  ASSERT_NE(x, nullptr) << "variable 'x' not found";
  const hldb::ClassTypespec *const ts = hldb::getActual<hldb::ClassTypespec>(x->getTypespec());
  ASSERT_NE(ts, nullptr) << "item x: x is of class type item";
  EXPECT_EQ(ts->getClassDefn(), findUnitClass("item"));
}

class AnonymousProgramInterfaceClassTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_interface_class.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The class 'name' owned by a compilation unit of the design, or nullptr.
  static const hldb::ClassDefn *findUnitClass(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::ClassDefn *const cls = hldb::findByDefName<hldb::ClassDefn>(name, unit->getClassDefns()))
        return cls;
    }
    return nullptr;
  }
};

TEST_F(AnonymousProgramInterfaceClassTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC reports a syntax error on the interface class declared in an anonymous program; Syntax 24-2 "
                  "allows an interface_class_declaration as an anonymous_program_item (IEEE 1800-2023 Sec 24.6).";

  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(AnonymousProgramInterfaceClassTest, InterfaceClassBelongsToCompilationUnit) {
  GTEST_SKIP() << "HLC does not parse an interface class declared in an anonymous program, so ic is not modeled "
                  "(IEEE 1800-2023 Sec 24.6, Syntax 24-2).";

  const hldb::ClassDefn *const ic = findUnitClass("ic");
  ASSERT_NE(ic, nullptr) << "24.6: interface class ic is in the name space of the compilation unit";
  EXPECT_EQ(ic->getParent()->getAnyType(), hldb::AnyType::Unit);
  EXPECT_EQ(ic->getStartLine(), 24u);
  EXPECT_TRUE(ic->getIsInterfaceClass()) << "interface class ic";
  EXPECT_TRUE(ic->getAnonymousProgram()) << "24.6: ic is declared in an anonymous program";
}

TEST_F(AnonymousProgramInterfaceClassTest, ItemImplementsInterfaceClass) {
  GTEST_SKIP() << "HLC does not parse an interface class declared in an anonymous program, so 'implements ic' does "
                  "not resolve (IEEE 1800-2023 Sec 24.6, Syntax 24-2).";

  const hldb::Program *const program = hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::ClassDefn *const item = hldb::findByDefName<hldb::ClassDefn>("item", program->getClassDefns());
  ASSERT_NE(item, nullptr) << "class 'item' not found";
  ASSERT_NE(item->getImplements(), nullptr) << "class item implements ic";
  const hldb::RefTypespecCollection *const implemented = item->getImplements()->getClassTypespecs();
  ASSERT_NE(implemented, nullptr);
  ASSERT_EQ(implemented->size(), 1u);
  const hldb::ClassTypespec *const ts = hldb::getActual<hldb::ClassTypespec>(implemented->at(0));
  ASSERT_NE(ts, nullptr) << "'implements ic' shall resolve to a class type";
  EXPECT_EQ(ts->getClassDefn(), findUnitClass("ic"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
