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

// IEEE 1800-2023 Sec 26.7: Annex G.7: the built-in package declares "class weak_reference #(type
// class T)" (Sec 8.30). "std::weak_reference #(obj) w;" (line 28) is a specialization of that class
// whose T is the user class obj (lines 23-25).
// Source: tests/Google/chapter-26/26.7--pkg_std_weak_reference.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/param_assign.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgStdWeakReferenceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.7--pkg_std_weak_reference.hlc"}); }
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
};

TEST_F(PkgStdWeakReferenceTest, WIsStdWeakReference) { ExpectStdClass("w", "weak_reference"); }

TEST_F(PkgStdWeakReferenceTest, ParameterIsUserClass) {
  const hldb::ClassDefn *const obj = getCuClass("obj");
  ASSERT_NE(obj, nullptr) << "class obj not found";
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr) << "module m not found";
  const hldb::Variable *const w = hldb::findByName<hldb::Variable>("w", m->getVariables());
  ASSERT_NE(w, nullptr) << "variable w not found";
  const hldb::ClassTypespec *const cts = hldb::getTypespec<hldb::ClassTypespec>(w);
  ASSERT_NE(cts, nullptr) << "the type of w is a class type";
  ASSERT_NE(cts->getParamAssigns(), nullptr) << "8.30: weak_reference #(obj) assigns its parameter T";
  ASSERT_EQ(cts->getParamAssigns()->size(), 1u);
  const hldb::ParamAssign *const pa = cts->getParamAssigns()->front();
  const hldb::Any *const lhs = hldb::getActual(pa->getLhs());
  ASSERT_NE(lhs, nullptr) << "the assigned parameter resolves";
  EXPECT_EQ(lhs->getAnyType(), hldb::AnyType::TypeParameter) << "G.7: 'type class T' is a type parameter";
  EXPECT_EQ(lhs->getName(), std::string_view("T")) << "G.7: the parameter of weak_reference is T";
  const hldb::ClassTypespec *const value = hldb::getTypespec<hldb::ClassTypespec>(pa->getRhs());
  ASSERT_NE(value, nullptr) << "the value of T is a class type";
  EXPECT_EQ(value->getClassDefn(), obj) << "8.30: T of std::weak_reference #(obj) is the user class obj";
}

TEST_F(PkgStdWeakReferenceTest, NoErrors) {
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
