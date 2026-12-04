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

// Tests for 8.26.6.3--diamond_relationship.sv (tags: 8.26.6.3)
//   15  module class_tb ();
//   16    interface class ibase;
//   17      pure virtual function void fn();
//   18    endclass
//   20    interface class ic1 extends ibase;
//   21      pure virtual function void fn1();
//   22    endclass
//   24    interface class ic2 extends ibase;
//   25      pure virtual function void fn2();
//   26    endclass
//   28    interface class ic3 extends ic1, ic2;
//   29      pure virtual function void fn3();
//   30    endclass
//   31  endmodule
//
// IEEE 1800-2023 Sec 8.26.3 (an interface class may extend several interface classes), 8.26.6.3
// (diamond relationship): ic3 reaches ibase through both ic1 and ic2. An interface class inherited
// from multiple sources is one and the same interface class, so ibase's fn is inherited only once
// and there is no name conflict; the file is legal.
//
// Checked:
//   - ibase, ic1, ic2 and ic3 are interface classes; none implements anything (Sec 8.26.2).
//   - Each declares exactly one pure virtual prototype returning void, with no arguments:
//     ibase fn, ic1 fn1, ic2 fn2, ic3 fn3. None redeclares fn.
//   - ibase extends nothing; ic1 and ic2 each extend ibase, and both resolve to the same ibase
//     definition (the diamond's apex is one class).
//   - ic3 extends ic1 then ic2, in source order.
//   - The file compiles without errors.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/function_decl.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/void_typespec.h>

#include <string_view>
#include <vector>

namespace hlc {

class DiamondRelationshipTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.6.3--diamond_relationship.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getClass(std::string_view name) {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    return hldb::findByDefName<hldb::ClassDefn>(name, top->getClassDefns());
  }

  // The classes named in the 'extends' list of 'className', in the order written.
  static std::vector<const hldb::ClassTypespec *> getBases(std::string_view className) {
    std::vector<const hldb::ClassTypespec *> result;
    const hldb::ClassDefn *const derived = getClass(className);
    if ((derived == nullptr) || (derived->getExtends() == nullptr)) return result;
    const hldb::RefTypespecCollection *const bases = derived->getExtends()->getClassTypespecs();
    if (bases == nullptr) return result;
    for (const hldb::RefTypespec *const base : *bases) {
      result.emplace_back(hldb::getActual<hldb::ClassTypespec>(base));
    }
    return result;
  }

  // Checks 'interface class <className> ...; pure virtual function void <fnName>(); endclass'.
  static void checkInterfaceClass(std::string_view className, std::string_view fnName) {
    const hldb::ClassDefn *const iface = getClass(className);
    ASSERT_NE(iface, nullptr) << "interface class '" << className << "' not found";
    EXPECT_TRUE(iface->getIsInterfaceClass()) << "Sec 8.26: " << className << " is declared 'interface class'";
    EXPECT_EQ(iface->getImplements(), nullptr) << "Sec 8.26.2: an interface class implements nothing";
    EXPECT_TRUE(iface->getMethods() == nullptr || iface->getMethods()->empty());
    ASSERT_NE(iface->getTaskFuncDecls(), nullptr);
    EXPECT_EQ(iface->getTaskFuncDecls()->size(), 1u) << className << " declares only " << fnName;
    const hldb::FunctionDecl *const fn = hldb::findByName<hldb::FunctionDecl>(fnName, iface->getTaskFuncDecls());
    ASSERT_NE(fn, nullptr) << className << " declares the prototype " << fnName;
    EXPECT_TRUE(fn->getMethod());
    EXPECT_TRUE(fn->getVirtual()) << "Sec 8.26: " << fnName << " is declared 'pure virtual'";
    EXPECT_TRUE(fn->getPure()) << "Sec 8.21: " << fnName << " is declared 'pure virtual'";
    EXPECT_TRUE(fn->getIODecls() == nullptr || fn->getIODecls()->empty()) << fnName << " has no arguments";
    ASSERT_NE(fn->getReturn(), nullptr);
    ASSERT_NE(fn->getReturn()->getActual(), nullptr);
    EXPECT_EQ(fn->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec);
  }
};

TEST_F(DiamondRelationshipTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(DiamondRelationshipTest, IbaseDeclaresFn) {
  checkInterfaceClass("ibase", "fn");
  const hldb::ClassDefn *const ibase = getClass("ibase");
  ASSERT_NE(ibase, nullptr);
  EXPECT_EQ(ibase->getExtends(), nullptr) << "ibase extends nothing";
}

TEST_F(DiamondRelationshipTest, Ic1DeclaresFn1) { checkInterfaceClass("ic1", "fn1"); }

TEST_F(DiamondRelationshipTest, Ic2DeclaresFn2) { checkInterfaceClass("ic2", "fn2"); }

TEST_F(DiamondRelationshipTest, Ic3DeclaresFn3) { checkInterfaceClass("ic3", "fn3"); }

// Lines 20 and 24: ic1 and ic2 each extend ibase, and both name the same interface class.
TEST_F(DiamondRelationshipTest, Ic1AndIc2ExtendTheSameIbase) {
  const hldb::ClassDefn *const ibase = getClass("ibase");
  ASSERT_NE(ibase, nullptr);
  for (const std::string_view name : {std::string_view("ic1"), std::string_view("ic2")}) {
    const std::vector<const hldb::ClassTypespec *> bases = getBases(name);
    ASSERT_EQ(bases.size(), 1u) << name << " extends one interface class";
    ASSERT_NE(bases.front(), nullptr) << name << "'s base is a class type";
    EXPECT_EQ(bases.front()->getDefName(), std::string_view("ibase"));
    EXPECT_EQ(bases.front()->getClassDefn(), ibase)
        << "Sec 8.26.6.3: " << name << " extends the one interface class ibase";
  }
}

// Line 28: 'interface class ic3 extends ic1, ic2;' (Sec 8.26.3), in the order written.
TEST_F(DiamondRelationshipTest, Ic3ExtendsIc1ThenIc2) {
  const std::vector<const hldb::ClassTypespec *> bases = getBases("ic3");
  ASSERT_EQ(bases.size(), 2u) << "Sec 8.26.3: ic3 extends two interface classes";
  const std::string_view expected[2] = {"ic1", "ic2"};
  for (size_t index = 0; index < 2; ++index) {
    ASSERT_NE(bases[index], nullptr) << "base " << index << " is a class type";
    EXPECT_EQ(bases[index]->getDefName(), expected[index]);
    EXPECT_EQ(bases[index]->getClassDefn(), getClass(expected[index]));
  }
}

TEST_F(DiamondRelationshipTest, CompilesWithoutErrors) {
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
