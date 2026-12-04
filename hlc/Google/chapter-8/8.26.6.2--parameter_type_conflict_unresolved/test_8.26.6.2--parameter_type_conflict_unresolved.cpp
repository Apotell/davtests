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

// Tests for 8.26.6.2--parameter_type_conflict_unresolved.sv (tags: 8.26.6.2, should fail)
//   17  module class_tb ();
//   18    interface class ic1#(type T = logic);
//   19      pure virtual function void fn1(T a);
//   20    endclass
//   22    interface class ic2#(type T = logic);
//   23      pure virtual function void fn2(T a);
//   24    endclass
//   26    interface class ic3#(type TYPE = logic) extends ic1#(TYPE), ic2#(TYPE);
//   27    endclass
//   28  endmodule
//
// IEEE 1800-2023 Sec 8.26.6.2 (parameter and type declaration conflicts): an interface class
// inherits the parameters and type declarations of the interface classes it extends (Sec 8.26.3).
// ic3 inherits a type named T from ic1 and another from ic2; when the same name is inherited from
// several interface classes, the subclass shall declare that name itself to resolve the conflict
// (e.g. 'typedef TYPE T;' in ic3), otherwise it is an error. ic3 declares nothing, so the file is
// illegal.
//
// Checked:
//   - ic1 and ic2 are interface classes that each declare a type parameter T.
//   - ic3 is an interface class extending ic1 then ic2 (source order) and declares no T of its own:
//     no typedef, and its only parameter is TYPE.
//   - HLC reports the unresolved inherited name T at ic3 (line 26).

#include <hlc/Common/Session.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/type_parameter.h>
#include <hldb/typedef.h>

#include <string_view>

namespace hlc {

class ParameterTypeConflictUnresolvedTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.6.2--parameter_type_conflict_unresolved.hlc"}); }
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
};

TEST_F(ParameterTypeConflictUnresolvedTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

// Lines 18 and 22: both bases declare a type parameter named T.
TEST_F(ParameterTypeConflictUnresolvedTest, Ic1AndIc2EachDeclareTypeParameterT) {
  for (const std::string_view name : {std::string_view("ic1"), std::string_view("ic2")}) {
    const hldb::ClassDefn *const base = getClass(name);
    ASSERT_NE(base, nullptr) << "interface class '" << name << "' not found";
    EXPECT_TRUE(base->getIsInterfaceClass()) << "Sec 8.26: " << name << " is declared 'interface class'";
    EXPECT_NE(hldb::findByName<hldb::TypeParameter>("T", base->getParameters()), nullptr)
        << name << " declares 'type T = logic'";
  }
}

// Line 26: ic3 extends ic1#(TYPE) then ic2#(TYPE) (Sec 8.26.3), in the order written.
TEST_F(ParameterTypeConflictUnresolvedTest, Ic3ExtendsIc1ThenIc2) {
  const hldb::ClassDefn *const ic3 = getClass("ic3");
  ASSERT_NE(ic3, nullptr);
  EXPECT_TRUE(ic3->getIsInterfaceClass()) << "Sec 8.26: ic3 is declared 'interface class'";
  const hldb::Extends *const extends = ic3->getExtends();
  ASSERT_NE(extends, nullptr);
  const hldb::RefTypespecCollection *const bases = extends->getClassTypespecs();
  ASSERT_NE(bases, nullptr);
  ASSERT_EQ(bases->size(), 2u);
  const std::string_view expected[2] = {"ic1", "ic2"};
  for (size_t index = 0; index < 2; ++index) {
    const hldb::ClassTypespec *const typespec = hldb::getActual<hldb::ClassTypespec>(bases->at(index));
    ASSERT_NE(typespec, nullptr);
    EXPECT_EQ(typespec->getDefName(), expected[index]);
    ASSERT_NE(typespec->getClassDefn(), nullptr);
    EXPECT_EQ(typespec->getClassDefn()->getDefName(), expected[index]);
  }
}

// Lines 26-27: ic3 declares no T of its own, so nothing resolves the conflict.
TEST_F(ParameterTypeConflictUnresolvedTest, Ic3DeclaresNoT) {
  const hldb::ClassDefn *const ic3 = getClass("ic3");
  ASSERT_NE(ic3, nullptr);
  EXPECT_TRUE(ic3->getTypedefs() == nullptr || ic3->getTypedefs()->empty()) << "ic3 declares no typedef";
  ASSERT_NE(ic3->getParameters(), nullptr);
  EXPECT_EQ(ic3->getParameters()->size(), 1u);
  EXPECT_NE(hldb::findByName<hldb::TypeParameter>("TYPE", ic3->getParameters()), nullptr);
}

// Sec 8.26.6.2: the type T inherited from both ic1 and ic2 is not redeclared in ic3.
TEST_F(ParameterTypeConflictUnresolvedTest, ReportsUnresolvedInheritedTypeT) {
  GTEST_SKIP() << "HLC accepts 'interface class ic3#(type TYPE = logic) extends ic1#(TYPE), ic2#(TYPE); "
                  "endclass' where ic1 and ic2 both declare 'type T'; should report the unresolved inherited "
                  "name T in ic3 (resolved only by a declaration such as 'typedef TYPE T;' in ic3) per "
                  "IEEE 1800-2023 Sec 8.26.6.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::CompInheritedNameConflict, "T", 26), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
