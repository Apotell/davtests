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

// IEEE 1800-2023 Sec 26.7: Syntax 26-5: "built_in_function_call ::= [ std :: ]
// function_subroutine_call". Annex G.5: the built-in package declares "function int randomize( ...
// );" (the scope randomize function of Sec 18.12). "std::randomize(x)" on line 25 calls that
// function with m's variable x as its argument.
// Source: tests/Google/chapter-26/26.7--pkg_std_randomize_call.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/assignment.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

// Collects the assignments, function calls and references of the design.
class LineCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::Any *> m_objects;

 protected:
  void visitAssignment(const hldb::Assignment *object) override { m_objects.emplace_back(object); }
  void visitFuncCall(const hldb::FuncCall *object) override { m_objects.emplace_back(object); }
  void visitRefObj(const hldb::RefObj *object) override { m_objects.emplace_back(object); }
};

class PkgStdRandomizeCallTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.7--pkg_std_randomize_call.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The class 'name' of the built-in package std (the generic class, not a specialization), or
  // nullptr.
  static const hldb::ClassDefn *getStdClass(std::string_view name) {
    const hldb::Package *const stdPkg = getPkg("std");
    return (stdPkg == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, stdPkg->getClassDefns());
  }

  // The class the type of 'object' names; for a specialization, the class it specializes.
  static const hldb::ClassDefn *getTypeClass(const hldb::Any *object) {
    const hldb::ClassTypespec *const cts = hldb::getTypespec<hldb::ClassTypespec>(object);
    if ((cts == nullptr) || (cts->getClassDefn() == nullptr)) return nullptr;
    const hldb::ClassDefn *const cd = cts->getClassDefn();
    return (cd->getSpecializedFrom() != nullptr) ? cd->getSpecializedFrom() : cd;
  }

  // Verifies that variable 'var' of module m is of the built-in class 'cls'.
  static void ExpectStdClass(std::string_view var, std::string_view cls) {
    const hldb::ClassDefn *const expected = getStdClass(cls);
    ASSERT_NE(expected, nullptr) << "class " << cls << " not found in package std";
    const hldb::Module *const m = getModule("m");
    ASSERT_NE(m, nullptr) << "module m not found";
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>(var, m->getVariables());
    ASSERT_NE(v, nullptr) << "variable " << var << " not found";
    const hldb::ClassDefn *const actual = getTypeClass(v);
    ASSERT_NE(actual, nullptr) << "26.7: the type of " << var << " resolves to a class";
    EXPECT_EQ(actual, expected) << "26.7: " << var << " is of the built-in class std::" << cls;
  }
  // The class 'name' declared in the compilation-unit scope, or nullptr.
  static const hldb::ClassDefn *getCuClass(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::ClassDefn *const c = hldb::findByDefName<hldb::ClassDefn>(name, unit->getClassDefns())) return c;
    }
    return nullptr;
  }

  // True if 'object' comes from this test's source file. The built-in std package has a source of
  // its own, with objects on the same line numbers.
  static bool isInSource(const hldb::Any *object) {
    const std::string_view file = object->getFile();
    const std::string_view source = "/26.7--pkg_std_randomize_call.sv";
    return (file.size() >= source.size()) && (file.substr(file.size() - source.size()) == source);
  }

  // The first object of class T that starts on 'line' (any column) of the source, or nullptr.
  template <typename T>
  static const T *findOnLine(uint32_t line) {
    LineCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      if ((object->getStartLine() != line) || !isInSource(object)) continue;
      if (const T *const t = any_cast<T>(object)) return t;
    }
    return nullptr;
  }

  // The reference named 'name' that starts on 'line' of the source, or nullptr.
  static const hldb::RefObj *findRef(std::string_view name, uint32_t line) {
    LineCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      if ((object->getStartLine() != line) || !isInSource(object)) continue;
      const hldb::RefObj *const ref = any_cast<hldb::RefObj>(object);
      if ((ref != nullptr) && (ref->getName() == name)) return ref;
    }
    return nullptr;
  }
};

TEST_F(PkgStdRandomizeCallTest, CallBindsToStdRandomize) {
  const hldb::Package *const stdPkg = getPkg("std");
  ASSERT_NE(stdPkg, nullptr) << "package std not found";
  const hldb::Function *const randomize = hldb::findByName<hldb::Function>("randomize", stdPkg->getTaskFuncs());
  ASSERT_NE(randomize, nullptr) << "function randomize not found in package std";
  const hldb::FuncCall *const call = findOnLine<hldb::FuncCall>(25);
  ASSERT_NE(call, nullptr) << "call std::randomize(x) on line 25 not found";
  ASSERT_NE(call->getTaskFunc(), nullptr) << "26.7: std::randomize(x) resolves";
  EXPECT_EQ(call->getTaskFunc(), randomize) << "26.7: std::randomize is the randomize function of package std";
}

TEST_F(PkgStdRandomizeCallTest, ArgumentIsModuleVariable) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr) << "module m not found";
  const hldb::Variable *const x = hldb::findByName<hldb::Variable>("x", m->getVariables());
  ASSERT_NE(x, nullptr) << "variable x not found";
  const hldb::FuncCall *const call = findOnLine<hldb::FuncCall>(25);
  ASSERT_NE(call, nullptr);
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::RefObj *const arg = call->getArguments()->front()->getHighConn<hldb::RefObj>();
  ASSERT_NE(arg, nullptr) << "the argument is a reference";
  EXPECT_EQ(arg->getActual(), x) << "18.12: the argument of std::randomize is m's x";
}

TEST_F(PkgStdRandomizeCallTest, NoErrors) {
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
