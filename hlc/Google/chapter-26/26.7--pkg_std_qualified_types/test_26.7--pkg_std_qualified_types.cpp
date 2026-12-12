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

// IEEE 1800-2023 Sec 26.7: "SystemVerilog provides a built-in package that can contain system types
// (e.g., classes) ... The contents of the standard built-in package are defined in Annex G." Annex
// G declares the classes semaphore, mailbox and process in package std. "The package name std
// followed by the package scope resolution operator :: can be used to unambiguously access names in
// the built-in package" (Syntax 26-5: built_in_data_type ::= [ std :: ] data_type_identifier).
// Lines 24-26 use std::semaphore, std::mailbox and std::process; the std of "std::semaphore" is the
// built-in package.
// Source: tests/Google/chapter-26/26.7--pkg_std_qualified_types.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgStdQualifiedTypesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.7--pkg_std_qualified_types.hlc"}); }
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

TEST_F(PkgStdQualifiedTypesTest, SemaphoreIsStdClass) { ExpectStdClass("s", "semaphore"); }

TEST_F(PkgStdQualifiedTypesTest, MailboxIsStdClass) { ExpectStdClass("mb", "mailbox"); }

TEST_F(PkgStdQualifiedTypesTest, ProcessIsStdClass) { ExpectStdClass("p", "process"); }

TEST_F(PkgStdQualifiedTypesTest, QualifierIsStdPackage) {
  const hldb::Package *const stdPkg = getPkg("std");
  ASSERT_NE(stdPkg, nullptr) << "package std not found";
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const s = hldb::findByName<hldb::Variable>("s", m->getVariables());
  ASSERT_NE(s, nullptr);
  ASSERT_NE(s->getTypespec(), nullptr);
  const hldb::AnyCollection *const path = s->getTypespec()->getPathElems();
  ASSERT_NE(path, nullptr) << "std::semaphore is a qualified type name";
  ASSERT_EQ(path->size(), 2u);
  const hldb::RefObj *const qualifier = any_cast<hldb::RefObj>(path->front());
  ASSERT_NE(qualifier, nullptr);
  EXPECT_EQ(qualifier->getName(), std::string_view("std"));
  EXPECT_EQ(qualifier->getActual(), stdPkg) << "26.7: std:: names the built-in package";
}

TEST_F(PkgStdQualifiedTypesTest, NoErrors) {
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
