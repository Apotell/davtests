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
// is a compilation-unit item, visible within its compilation unit after its declaration. Without -fileunit
// both files form one compilation unit in the order they are compiled; unit_items.sv is compiled first, so
// top (use_unit_items.sv) sees what it declares:
//   - C #(8) h;   a variable of a specialization of class C (Sec 8.25), not a net with a delay
//   - ck c1 (a);  an instance of checker ck (Sec 17.3)
//   - pr(a), sq(a) in the assertions: instances of property pr and sequence sq (Sec 16.12, 16.8)
// Sources: tests/CrossFile/unit_items.sv, tests/CrossFile/use_unit_items.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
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

// Collects the declarations of classes, checkers, properties and sequences, and the property and sequence
// instances.
class UnitItemCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::Any *> m_objects;

 protected:
  void visitCheckerDecl(const hldb::CheckerDecl *object) override { m_objects.emplace_back(object); }
  void visitClassDefn(const hldb::ClassDefn *object) override { m_objects.emplace_back(object); }
  void visitPropertyDecl(const hldb::PropertyDecl *object) override { m_objects.emplace_back(object); }
  void visitPropertyInst(const hldb::PropertyInst *object) override { m_objects.emplace_back(object); }
  void visitSequenceDecl(const hldb::SequenceDecl *object) override { m_objects.emplace_back(object); }
  void visitSequenceInst(const hldb::SequenceInst *object) override { m_objects.emplace_back(object); }
};

class CrossFileUnitItemsNoFileUnitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CrossFileUnitItemsNoFileUnit.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // The first object of class T in the design whose name (definition name for a class) is 'name', and,
  // when 'scope' is given, that is inside it.
  template <typename T>
  static const T *find(std::string_view name, const hldb::Any *scope = nullptr) {
    UnitItemCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      const T *const t = any_cast<T>(object);
      if (t == nullptr) continue;
      if ((scope != nullptr) && !hldb::isAncestor(object, scope)) continue;
      std::string_view written = t->getName();
      if (const hldb::ClassDefn *const cd = any_cast<hldb::ClassDefn>(object)) written = cd->getDefName();
      if (written == name) return t;
    }
    return nullptr;
  }
};

TEST_F(CrossFileUnitItemsNoFileUnitTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes + stats.m_errors, 0) << "3.12.1: every item of the compilation unit is visible";
}

TEST_F(CrossFileUnitItemsNoFileUnitTest, ClassVariable) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const h = hldb::findByName<hldb::Variable>("h", top->getVariables());
  ASSERT_NE(h, nullptr) << "C #(8) h; declares a variable, not a net with a delay";
  ASSERT_NE(h->getTypespec(), nullptr);
  ASSERT_NE(h->getTypespec()->getActual(), nullptr) << "C #(8) resolves";
  ASSERT_EQ(h->getTypespec()->getActual()->getAnyType(), hldb::AnyType::ClassTypespec);
  const hldb::ClassTypespec *const ts = any_cast<hldb::ClassTypespec>(h->getTypespec()->getActual());
  ASSERT_NE(ts->getClassDefn(), nullptr);
  EXPECT_EQ(ts->getClassDefn()->getDefName(), std::string_view("C")) << "8.25: a specialization of C";
}

// An instantiation is a RefInstance (as for a module) whose typespec names what it instantiates.
TEST_F(CrossFileUnitItemsNoFileUnitTest, CheckerInstance) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const c1 = hldb::findByName<hldb::RefInstance>("c1", top->getRefInstances());
  ASSERT_NE(c1, nullptr) << "ck c1 (a); is an instantiation";
  ASSERT_NE(c1->getTypespec(), nullptr);
  ASSERT_NE(c1->getTypespec()->getActual(), nullptr) << "ck resolves";
  ASSERT_EQ(c1->getTypespec()->getActual()->getAnyType(), hldb::AnyType::CheckerTypespec)
      << "17.3: an instance of checker ck";
  const hldb::CheckerTypespec *const ts = any_cast<hldb::CheckerTypespec>(c1->getTypespec()->getActual());
  ASSERT_NE(ts->getCheckerDecl(), nullptr);
  EXPECT_EQ(ts->getCheckerDecl(), find<hldb::CheckerDecl>("ck"));
}

TEST_F(CrossFileUnitItemsNoFileUnitTest, PropertyInstance) {
  const hldb::PropertyInst *const pr = find<hldb::PropertyInst>("pr", getTop());
  ASSERT_NE(pr, nullptr) << "pr(a) is a property instance";
  ASSERT_NE(pr->getPropertyDecl(), nullptr);
  EXPECT_EQ(pr->getPropertyDecl(), find<hldb::PropertyDecl>("pr"));
}

TEST_F(CrossFileUnitItemsNoFileUnitTest, SequenceInstance) {
  const hldb::SequenceInst *const sq = find<hldb::SequenceInst>("sq", getTop());
  ASSERT_NE(sq, nullptr) << "sq(a) is a sequence instance";
  ASSERT_NE(sq->getSequenceDecl(), nullptr);
  EXPECT_EQ(sq->getSequenceDecl(), find<hldb::SequenceDecl>("sq"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
