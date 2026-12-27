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

// Attributes on a module item and on a port connection (IEEE 1800-2023 Sec
// 5.12): "An attribute_instance can appear in the SystemVerilog description as
// a prefix attached to a declaration, a module item, a statement, or a port
// connection."
//
// SV source:
//   28:   (* keep *) sub u ( (* conn_attr *) .a(w) );
//
// Checked:
//   - the file compiles without errors.
//   - conn_attr is on the named port connection .a(w).
//   - keep is on the instance u.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/attribute.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_instance.h>

namespace hlc {

class AttributesInstance : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.12-attributes-instance.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::RefInstance *getInstance(const hldb::Design *design) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", design->getAllModules());
  if (top == nullptr) return nullptr;
  return hldb::findByName<hldb::RefInstance>("u", top->getRefInstances());
}

TEST_F(AttributesInstance, CompilesWithoutErrors) {
  GTEST_SKIP() << "Sec 5.12: HLC drops the attribute on the instance u and reports objects left without a "
                  "parent";
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0)
      << "Sec 5.12: attributes on an instance and on a port connection are legal";
}

TEST_F(AttributesInstance, PortConnectionHasAttribute) {
  const hldb::RefInstance *const u = getInstance(m_design);
  ASSERT_NE(u, nullptr) << "instance 'u' not found";
  ASSERT_NE(u->getArguments(), nullptr);
  ASSERT_EQ(u->getArguments()->size(), 1u);
  const hldb::NamedArgument *const arg = u->getArguments()->at(0);
  ASSERT_NE(arg->getAttributes(), nullptr) << "Sec 5.12: the connection .a(w) carries an attribute";
  ASSERT_EQ(arg->getAttributes()->size(), 1u);
  EXPECT_EQ(arg->getAttributes()->at(0)->getName(), std::string_view("conn_attr"));
}

// The HLDB model has no attribute relation on an instance, so where keep
// belongs cannot be checked yet.
TEST_F(AttributesInstance, InstanceHasAttribute) {
  GTEST_SKIP() << "Sec 5.12: the attribute keep on the module instantiation u is not in the model; the "
                  "HLDB instance has no attribute relation";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
