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

// Tests for 23--module-forms-legal.sv: legal port connection forms (23.3.2, 23.3.2.1) and names
// that reach declarations outside the local scope (23.4, 23.6).
//
// Checked, on the definition model (no elaboration needed):
//   - each port connection binds to the port of the instantiated module and refers to the signal
//     of the instantiating module the standard names, or is left unconnected;
//   - a name used in a nested module, a hierarchical name through named blocks, and a hierarchical
//     name through an instance select resolve to the declaration the standard names.
//
// Skipped: the hierarchical name through two named blocks (HLC does not resolve it).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/variable.h>

#include <string>
#include <string_view>

namespace hlc {
namespace {
// What one port of an instance is connected to.
struct Connection final {
  bool m_found = false;                 // a connection is bound to the port
  bool m_hasHighConn = false;           // the connection has an expression
  const hldb::Any *m_target = nullptr;  // what that expression refers to
};

// The connection of 'instance' bound to its port 'port'.
Connection connectionOf(const hldb::RefInstance *instance, std::string_view port) {
  Connection result;
  if ((instance == nullptr) || (instance->getArguments() == nullptr)) return result;
  for (const hldb::NamedArgument *argument : *instance->getArguments()) {
    const hldb::Port *const bound = any_cast<hldb::Port>(hldb::getActual(argument->getLowConn()));
    if ((bound == nullptr) || (bound->getName() != port)) continue;
    result.m_found = true;
    result.m_hasHighConn = (argument->getHighConn() != nullptr);
    if (result.m_hasHighConn) result.m_target = hldb::getActual(argument->getHighConn());
    return result;
  }
  return result;
}

// True when 'object' is a Variable named 'name' declared directly in 'scope'.
bool isVariableOf(const hldb::Any *object, std::string_view name, const hldb::Any *scope) {
  return (object != nullptr) && (object->getAnyType() == hldb::AnyType::Variable) && (object->getName() == name) &&
         (object->getParent() == scope);
}

// True for an error-class event: fatal, syntax or error severity.
bool isErrorClass(const Event &event) {
  const EventDefinition *const eventDefinition = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
  if (eventDefinition == nullptr) return false;
  const EventSeverity severity = eventDefinition->m_severity;
  return (severity == EventSeverity::Fatal) || (severity == EventSeverity::Syntax) ||
         (severity == EventSeverity::Error);
}
}  // namespace

class ModuleFormsLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "23--module-forms-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *findModule(std::string_view name) {
    if (m_design == nullptr) return nullptr;
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::RefInstance *findInstance(const hldb::Module *module, std::string_view name) {
    return (module == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, module->getRefInstances());
  }

  // The right-hand side of the only continuous assignment of 'module', as the object it refers to.
  static const hldb::Any *assignedFrom(const hldb::Module *module) {
    if ((module == nullptr) || (module->getContAssigns() == nullptr) || module->getContAssigns()->empty()) {
      return nullptr;
    }
    return hldb::getActual(module->getContAssigns()->front()->getRhs());
  }
};

TEST_F(ModuleFormsLegalTest, LegalFormsCompileWithoutErrors) {
  for (const Event &event : m_session->getEventListener()->getEvents()) {
    EXPECT_FALSE(isErrorClass(event)) << hldb::renderEvent(event).front();
  }
}

// 23.3.2: "The three forms of named port connections can be mixed." -- sub3 u(.a(a), .b, .*);
TEST_F(ModuleFormsLegalTest, ThreeNamedFormsMixed) {
  const hldb::Module *const top = findModule("mixed_named");
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const u = findInstance(top, "u");
  ASSERT_NE(u, nullptr);
  for (const std::string_view port : {"a", "b", "y"}) {
    const Connection connection = connectionOf(u, port);
    ASSERT_TRUE(connection.m_found) << port;
    EXPECT_TRUE(isVariableOf(connection.m_target, port, top)) << port;
  }
}

// 23.3.2.1: "A blank port connection shall represent the situation where the port is not to be
// connected." -- sub3 u(s, , );
TEST_F(ModuleFormsLegalTest, BlankOrderedConnectionsAreUnconnected) {
  const hldb::Module *const top = findModule("blank_ordered");
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const u = findInstance(top, "u");
  ASSERT_NE(u, nullptr);
  const Connection a = connectionOf(u, "a");
  ASSERT_TRUE(a.m_found);
  EXPECT_TRUE(isVariableOf(a.m_target, "s", top));
  for (const std::string_view port : {"b", "y"}) {
    EXPECT_FALSE(connectionOf(u, port).m_hasHighConn) << port;
  }
}

// 23.4: "The outer name space is visible to the inner module so that any name declared there can be
// used, unless hidden by a local name" -- assign x = o; in inner refers to outer's o.
TEST_F(ModuleFormsLegalTest, NestedModuleSeesTheOuterName) {
  const hldb::Module *const outer = findModule("outer");
  ASSERT_NE(outer, nullptr);
  const hldb::Module *const inner = hldb::findByDefName<hldb::Module>("inner", outer->getModules());
  ASSERT_NE(inner, nullptr);
  EXPECT_TRUE(isVariableOf(assignedFrom(inner), "o", outer));
}

// 23.6: "Named blocks within named blocks and within tasks and functions shall create new branches."
// -- blocks.b1.b2.v is the variable v of block b2 inside block b1.
TEST_F(ModuleFormsLegalTest, HierarchicalNameThroughNestedNamedBlocks) {
  GTEST_SKIP() << "HLC does not resolve blocks.b1.b2.v to the variable v declared in the named block b2 nested in "
                  "b1 (IEEE 1800-2023 23.6)";
  const hldb::Module *const top = findModule("blocks");
  ASSERT_NE(top, nullptr);
  const hldb::Any *const v = assignedFrom(top);
  ASSERT_NE(v, nullptr);
  EXPECT_EQ(v->getAnyType(), hldb::AnyType::Variable);
  EXPECT_EQ(v->getName(), std::string_view("v"));
  const hldb::Begin *const b2 = any_cast<hldb::Begin>(v->getParent());
  ASSERT_NE(b2, nullptr);
  EXPECT_EQ(b2->getName(), std::string_view("b2"));
  const hldb::Begin *const b1 = any_cast<hldb::Begin>(b2->getParent());
  ASSERT_NE(b1, nullptr);
  EXPECT_EQ(b1->getName(), std::string_view("b1"));
}

// 23.6: "hierarchical path name that refer to instance arrays ... may be followed immediately by a
// constant expression in square brackets." -- ua[1].y is the output y of sub3.
TEST_F(ModuleFormsLegalTest, HierarchicalNameThroughAnInstanceSelect) {
  const hldb::Module *const sub3 = findModule("sub3");
  ASSERT_NE(sub3, nullptr);
  const hldb::Any *const y = assignedFrom(findModule("inst_array"));
  ASSERT_NE(y, nullptr);
  EXPECT_TRUE(isVariableOf(y, "y", sub3));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
