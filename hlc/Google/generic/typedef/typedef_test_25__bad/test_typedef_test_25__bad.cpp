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

// A packed struct typedef whose member ranges use undeclared names (IEEE 1800-2023 Sec 6.18, Sec 7.2.1):
//
//   typedef struct packed {
//     reg  [A-1:0] addr;         // line 21
//     reg [D-1:0] data;          // line 22
//   `ifndef FOO
//     reg  [E-1:0] ecc;          // line 24
//   `endif //  `ifndef FOO
//     reg   [M-1:0] mask;        // line 26
//     reg         parity;
//   } req_t;
//   module test;
//   endmodule
//
// FOO is not defined, so ecc is compiled. The source shall be rejected:
// - CompUndefinedVariable: every name used in an expression shall resolve to a declaration (Sec 23.9); an
// implicit net is never created for these uses (Sec 6.10). A, D, E and M are such names.
//
// Source: tests/Google/generic/typedef/typedef_test_25__bad.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/ref_typespec.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/typedef.h>
#include <hldb/typespec_member.h>
#include <hldb/unit.h>

#include <gtest/gtest.h>

namespace hlc {

class TypedefTest25BadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "typedef_test_25__bad.hlc"}); }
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

TEST_F(TypedefTest25BadTest, ReportsCompUndefinedVariable) {
  // line 21: reg  [A-1:0] addr;
  // line 22: reg [D-1:0] data;
  // line 24: reg  [E-1:0] ecc;
  // line 26: reg   [M-1:0] mask;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 21, 9), nullptr) << "A at line 21";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("D"), 22, 8), nullptr) << "D at line 22";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("E"), 24, 9), nullptr) << "E at line 24";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("M"), 26, 10), nullptr) << "M at line 26";
}

TEST_F(TypedefTest25BadTest, StructHasFiveMembers) {
  const hldb::Typedef *const req = getUnitTypedef("req_t");
  ASSERT_NE(req, nullptr) << "typedef 'req_t' not found";
  ASSERT_NE(req->getAlias(), nullptr);
  const hldb::StructTypespec *const ts = req->getAlias()->getActual<hldb::StructTypespec>();
  ASSERT_NE(ts, nullptr) << "req_t shall name a struct type";
  const hldb::Struct *const s = ts->getStruct();
  ASSERT_NE(s, nullptr);
  EXPECT_TRUE(s->getPacked());
  ASSERT_NE(s->getMembers(), nullptr);
  ASSERT_EQ(s->getMembers()->size(), 5u) << "ecc is compiled: FOO is not defined";
  const char *const names[] = {"addr", "data", "ecc", "mask", "parity"};
  for (size_t i = 0; i < 5u; ++i) EXPECT_EQ(s->getMembers()->at(i)->getName(), std::string_view(names[i]));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
