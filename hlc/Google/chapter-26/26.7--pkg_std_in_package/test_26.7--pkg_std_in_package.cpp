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

// IEEE 1800-2023 Sec 26.7: the declarations of the built-in package "are directly available in any
// other scope (like system tasks and system functions) unless they are redefined by user code".
// Package p declares "semaphore s;" (line 24); s is of the built-in class semaphore. This does not
// break the rule of Sec 26.2 that a package shall not refer to items defined in the
// compilation-unit scope: semaphore is declared in std, not in the compilation unit.
// Source: tests/Google/chapter-26/26.7--pkg_std_in_package.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgStdInPackageTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.7--pkg_std_in_package.hlc"}); }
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

  // Verifies that variable 'var' in 'variables' (the variables of 'where') is of the built-in class
  // 'cls'.
  static void ExpectVarIsStdClass(const hldb::VariableCollection *variables, std::string_view var, std::string_view cls,
                                  std::string_view where) {
    const hldb::ClassDefn *const expected = getStdClass(cls);
    ASSERT_NE(expected, nullptr) << "class " << cls << " not found in package std";
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>(var, variables);
    ASSERT_NE(v, nullptr) << "variable " << var << " not found in " << where;
    const hldb::ClassDefn *const actual = getTypeClass(v);
    ASSERT_NE(actual, nullptr) << "26.7: the type of " << var << " resolves to a class";
    EXPECT_EQ(actual, expected) << "26.7: " << var << " in " << where << " is of the built-in class std::" << cls;
  }
};

TEST_F(PkgStdInPackageTest, SemaphoreIsStdClass) {
  const hldb::Package *const p = getPkg("p");
  ASSERT_NE(p, nullptr) << "package p not found";
  ExpectVarIsStdClass(p->getVariables(), "s", "semaphore", "package p");
}

TEST_F(PkgStdInPackageTest, NoErrors) {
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
