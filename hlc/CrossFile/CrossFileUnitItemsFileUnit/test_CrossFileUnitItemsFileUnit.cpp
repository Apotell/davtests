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

// IEEE 1800-2023 Sec 3.12.1: a class, checker, property or sequence declared outside any design element
// is a compilation-unit item, visible only within its own compilation unit. With -fileunit each file is
// its own compilation unit, so nothing unit_items.sv declares is visible in top (use_unit_items.sv): C,
// ck, pr and sq name nothing there, and none of them may resolve to unit_items.sv's declarations.
// Sources: tests/CrossFile/unit_items.sv, tests/CrossFile/use_unit_items.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/checker_decl.h>
#include <hldb/checker_typespec.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/property_decl.h>
#include <hldb/property_inst.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_typespec.h>
#include <hldb/sequence_decl.h>
#include <hldb/sequence_inst.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>
#include <vector>

namespace hlc {

// Collects the declarations of checkers, properties and sequences, and the property and sequence instances.
class UnitItemCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::Any *> m_objects;

 protected:
  void visitCheckerDecl(const hldb::CheckerDecl *object) override { m_objects.emplace_back(object); }
  void visitPropertyDecl(const hldb::PropertyDecl *object) override { m_objects.emplace_back(object); }
  void visitPropertyInst(const hldb::PropertyInst *object) override { m_objects.emplace_back(object); }
  void visitSequenceDecl(const hldb::SequenceDecl *object) override { m_objects.emplace_back(object); }
  void visitSequenceInst(const hldb::SequenceInst *object) override { m_objects.emplace_back(object); }
};

class CrossFileUnitItemsFileUnitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CrossFileUnitItemsFileUnit.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static std::vector<const hldb::Any *> collect() {
    UnitItemCollector collector;
    collector.visit(m_design);
    return collector.m_objects;
  }

  template <typename T>
  static const T *findDecl(std::string_view name) {
    for (const hldb::Any *const object : collect()) {
      const T *const t = any_cast<T>(object);
      if ((t != nullptr) && (t->getName() == name)) return t;
    }
    return nullptr;
  }
};

// The declarations are built in unit_items.sv's own compilation unit.
TEST_F(CrossFileUnitItemsFileUnitTest, DeclarationsExist) {
  EXPECT_NE(findDecl<hldb::CheckerDecl>("ck"), nullptr);
  EXPECT_NE(findDecl<hldb::PropertyDecl>("pr"), nullptr);
  EXPECT_NE(findDecl<hldb::SequenceDecl>("sq"), nullptr);
}

// Nothing in top refers to unit_items.sv's checker, property or sequence.
TEST_F(CrossFileUnitItemsFileUnitTest, InstancesInTopDoNotResolve) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::CheckerDecl *const ck = findDecl<hldb::CheckerDecl>("ck");
  const hldb::PropertyDecl *const pr = findDecl<hldb::PropertyDecl>("pr");
  const hldb::SequenceDecl *const sq = findDecl<hldb::SequenceDecl>("sq");
  // An instantiation is a RefInstance whose typespec names what it instantiates.
  const hldb::RefInstance *const c1 = hldb::findByName<hldb::RefInstance>("c1", top->getRefInstances());
  if ((c1 != nullptr) && (c1->getTypespec() != nullptr)) {
    if (const hldb::CheckerTypespec *const ts = any_cast<hldb::CheckerTypespec>(c1->getTypespec()->getActual())) {
      EXPECT_TRUE((ck == nullptr) || (ts->getCheckerDecl() != ck)) << "3.12.1: ck is in another unit";
    }
  }
  for (const hldb::Any *const object : collect()) {
    if (!hldb::isAncestor(object, top)) continue;
    if (const hldb::PropertyInst *const pi = any_cast<hldb::PropertyInst>(object)) {
      EXPECT_TRUE((pr == nullptr) || (pi->getPropertyDecl() != pr)) << "3.12.1: pr is in another unit";
    } else if (const hldb::SequenceInst *const si = any_cast<hldb::SequenceInst>(object)) {
      EXPECT_TRUE((sq == nullptr) || (si->getSequenceDecl() != sq)) << "3.12.1: sq is in another unit";
    }
  }
}

// C #(8) h; does not name unit_items.sv's class C.
TEST_F(CrossFileUnitItemsFileUnitTest, ClassIsNotVisible) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const h = hldb::findByName<hldb::Variable>("h", top->getVariables());
  if ((h == nullptr) || (h->getTypespec() == nullptr)) return;
  const hldb::ClassTypespec *const ts = any_cast<hldb::ClassTypespec>(h->getTypespec()->getActual());
  if (ts == nullptr) return;
  EXPECT_EQ(ts->getClassDefn(), nullptr) << "3.12.1: C is in another unit";
}

TEST_F(CrossFileUnitItemsFileUnitTest, ReportsUnsupportedTypespec) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("C"), 22, 3), nullptr)
      << "C at use_unit_items.sv:22";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ck"), 23, 3), nullptr)
      << "ck at use_unit_items.sv:23";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
