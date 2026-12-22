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

// A typedef of an undeclared type (IEEE 1800-2023 Sec 6.18):
//
//   typedef some_other_type myalias;          // line 18
//   module test;
//   endmodule
//
// some_other_type is declared nowhere, so the source shall be rejected:
// - UnsupportedTypespec: a type name shall resolve to a declared type (Sec 6.18, Sec 26.3).
//
// Source: tests/Google/generic/typedef/typedef_test_8__bad.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/ref_typespec.h>
#include <hldb/typedef.h>
#include <hldb/unit.h>

#include <gtest/gtest.h>

namespace hlc {

class TypedefTest8BadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "typedef_test_8__bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The typedef 'name' declared in a compilation unit of the design, or nullptr.
  static const hldb::Typedef *getUnitTypedef(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::Typedef *const t = hldb::findByName<hldb::Typedef>(name, unit->getTypedefs())) return t;
    }
    return nullptr;
  }
};

TEST_F(TypedefTest8BadTest, ReportsUnsupportedTypespec) {
  // line 18: typedef some_other_type myalias;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("some_other_type"), 18, 9), nullptr)
      << "some_other_type at line 18";
}

TEST_F(TypedefTest8BadTest, TypedefMyaliasIsDeclared) {
  const hldb::Typedef *const alias = getUnitTypedef("myalias");
  ASSERT_NE(alias, nullptr) << "typedef 'myalias' not found";
  ASSERT_NE(alias->getAlias(), nullptr);
  EXPECT_EQ(alias->getAlias()->getName(), std::string_view("some_other_type"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
