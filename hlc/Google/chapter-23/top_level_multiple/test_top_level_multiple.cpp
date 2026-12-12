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

// Test for tests/Google/chapter-23/23.3.1--top-level-multiple.sv
//
// THE SOURCE
//
//   19: module leaf;
//   20: endmodule
//   21:
//   22: module mid;
//   23:   leaf l1 ();
//   24: endmodule
//   25:
//   26: module top_a;
//   27:   mid m1 ();
//   28: endmodule
//   29:
//   30: module top_b;
//   31: endmodule
//
// WHAT THE LRM (IEEE 1800-2023) SAYS ABOUT IT
//
// "Top-level modules are modules that are included in the SystemVerilog
// source text, but do not appear in any module instantiation statement"
// (23.3.1). "A top-level module is implicitly instantiated once, and its
// instance name is the same as the module name." (23.3.1). leaf and mid
// are instantiated, so the top-level modules are top_a and top_b.
// "Explicit module instantiation creates a hierarchical instance of a
// module." (23.3.2). In the object model a module holds its child instances
// in the relation module (Module::getModules(), 37.5), top-level modules
// are reached by Design::getTopModules() (37.5 detail 1), getTopModule() is
// TRUE only for them (37.5), and an instance's hierarchical name (37.10)
// chains its parents' names.
//
// THE MODEL
//
// HLC's graph is a definition model: it holds everything the source says,
// so that an instance model can be built from it. An instantiation is an
// unelaborated instance (Module::getRefInstances()) bound through its
// typespec to the definition it names, with its parameter and port
// connections bound to that definition's parameters and ports. Those
// bindings are checked unconditionally. The top-level instances and the
// instance tree exist only in an elaborated model (23.3); those tests skip
// unless m_design->getElaborated(), so they run once HLC elaborates.
//
// WHAT IS CHECKED (one fact per test, in source order)
//
//   CompilesWithoutErrors           no fatal, syntax or error event
//   InstantiationsAreBound          top_a's m1 is bound to mid and mid's l1
//                                   to leaf
//   TopAAndTopBAreNeverInstantiated no instantiation names top_a or top_b
//                                   (23.3.1)
//   TopLevelInstancesAreTopAAndTopB elaborated model only: the top-level
//                                   instances are exactly top_a and top_b
//   TopAHoldsInstanceM1OfMid        elaborated model only: top_a holds m1, an
//                                   instance of mid
//   M1IsNotATopModule               elaborated model only: m1's
//                                   getTopModule() is FALSE
//   M1HoldsInstanceL1OfLeaf         elaborated model only: m1 holds l1, an
//                                   instance of leaf
//   L1InstancePathIsTopAM1L1        elaborated model only: l1's instance path
//                                   is top_a.m1.l1
//
// SKIPPED (GTEST_SKIP; the real assertions stay below the skip)
//
//   TopLevelInstancesAreTopAAndTopB, TopAHoldsInstanceM1OfMid,
//   M1IsNotATopModule, M1HoldsInstanceL1OfLeaf, L1InstancePathIsTopAM1L1:
//   HLC builds a definition model only, so there are no top-level instances
//   and no instance tree.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/case_item.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_case.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_typespec.h>

#include <algorithm>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {
namespace {
// The reason the instance-model tests are skipped while HLC builds a definition model only.
constexpr std::string_view kNotElaborated =
    "HLC builds a definition model only, with no top-level instances or instance tree to check (IEEE 1800-2023 "
    "23.3.1)";

// True for an error-class event: fatal, syntax or error severity.
bool isErrorClass(const Event &event) {
  const EventDefinition *const eventDefinition = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
  if (eventDefinition == nullptr) return false;
  const EventSeverity severity = eventDefinition->m_severity;
  return (severity == EventSeverity::Fatal) || (severity == EventSeverity::Syntax) ||
         (severity == EventSeverity::Error);
}

// One event as hldb::renderEvent() prints it, one line per output line, so that a
// failing test shows what was reported and where.
std::string describeEvent(const Event &event) {
  std::ostringstream oss;
  const std::vector<std::string> lines = hldb::renderEvent(event);
  std::copy(lines.cbegin(), lines.cend(), std::ostream_iterator<std::string>(oss, "\n"));
  return oss.str();
}

// The objects in 'collection'; none for a null collection.
template <typename T>
std::vector<const T *> toVector(const hldb::CollectionT<T> *collection) {
  std::vector<const T *> result;
  if (collection == nullptr) return result;
  for (const T *object : *collection) result.emplace_back(object);
  return result;
}

// The object named 'name' among 'objects', or nullptr.
template <typename T>
const T *findNamed(const std::vector<const T *> &objects, std::string_view name) {
  for (const T *object : objects) {
    if (object->getName() == name) return object;
  }
  return nullptr;
}

// The names of 'objects', comma-separated, sorted when 'sorted' is true.
template <typename T>
std::string namesOf(const std::vector<const T *> &objects, bool sorted) {
  std::vector<std::string> names;
  for (const T *object : objects) names.emplace_back(object->getName());
  if (sorted) std::sort(names.begin(), names.end());
  std::string result;
  for (const std::string &name : names) {
    if (!result.empty()) result += ", ";
    result += name;
  }
  return result;
}
// The name of the definition an unelaborated instance is bound to (the module its typespec names), or "" when it
// is not bound to a module.
std::string_view boundDefinition(const hldb::RefInstance *instance) {
  if ((instance == nullptr) || (instance->getTypespec() == nullptr)) return "";
  const hldb::ModuleTypespec *const definition = instance->getTypespec()->getActual<hldb::ModuleTypespec>();
  return (definition == nullptr) ? std::string_view() : definition->getDefName();
}

// The hierarchical path of 'object' made of its getName() and those of its parents up to the design, e.g.
// "top.A.B.C.x" (23.6).
std::string instancePath(const hldb::Any *object) {
  std::string path;
  for (const hldb::Any *node = object; (node != nullptr) && (node->getAnyType() != hldb::AnyType::Design);
       node = node->getParent()) {
    path = path.empty() ? std::string(node->getName()) : std::string(node->getName()) + "." + path;
  }
  return path;
}

// Adds to 'instances' the unelaborated instances that 'object' declares: a definition's own and those in its
// generate constructs, at any depth.
void collectRefInstances(const hldb::Any *object, std::vector<const hldb::RefInstance *> &instances) {
  if (object == nullptr) return;
  if (const hldb::RefInstance *const instance = any_cast<hldb::RefInstance>(object)) {
    instances.emplace_back(instance);
  } else if (const hldb::Module *const module = any_cast<hldb::Module>(object)) {
    if (module->getRefInstances() != nullptr) {
      for (const hldb::RefInstance *child : *module->getRefInstances()) collectRefInstances(child, instances);
    }
    if (module->getGenStmts() != nullptr) {
      for (const hldb::Any *statement : *module->getGenStmts()) collectRefInstances(statement, instances);
    }
  } else if (const hldb::GenRegion *const region = any_cast<hldb::GenRegion>(object)) {
    if (region->getStmts() != nullptr) {
      for (const hldb::Any *statement : *region->getStmts()) collectRefInstances(statement, instances);
    }
  } else if (const hldb::GenBlock *const block = any_cast<hldb::GenBlock>(object)) {
    // IEEE 1800-2023 Sec 37.85: a generate block lists its instances in their own relation and, as in a
    // module, its nested generate constructs in vpiGenStmt.
    if (block->getRefInstances() != nullptr) {
      for (const hldb::RefInstance *instance : *block->getRefInstances()) collectRefInstances(instance, instances);
    }
    if (block->getGenStmts() != nullptr) {
      for (const hldb::Any *statement : *block->getGenStmts()) collectRefInstances(statement, instances);
    }
  } else if (const hldb::GenIf *const genIf = any_cast<hldb::GenIf>(object)) {
    collectRefInstances(genIf->getStmt(), instances);
  } else if (const hldb::GenIfElse *const genIfElse = any_cast<hldb::GenIfElse>(object)) {
    collectRefInstances(genIfElse->getStmt(), instances);
    collectRefInstances(genIfElse->getElseStmt(), instances);
  } else if (const hldb::GenFor *const genFor = any_cast<hldb::GenFor>(object)) {
    collectRefInstances(genFor->getStmt(), instances);
  } else if (const hldb::GenCase *const genCase = any_cast<hldb::GenCase>(object)) {
    if (genCase->getCaseItems() != nullptr) {
      for (const hldb::CaseItem *item : *genCase->getCaseItems()) collectRefInstances(item->getStmt(), instances);
    }
  }
}

// The definitions that no module instantiation statement names (23.3.1), comma-separated, sorted.
std::string neverInstantiated(const hldb::Design *design) {
  if ((design == nullptr) || (design->getAllModules() == nullptr)) return "<no design>";
  std::vector<const hldb::RefInstance *> instances;
  for (const hldb::Module *module : *design->getAllModules()) collectRefInstances(module, instances);
  std::vector<std::string> names;
  for (const hldb::Module *module : *design->getAllModules()) {
    const std::string_view name = module->getDefName();
    const bool named = std::any_of(instances.cbegin(), instances.cend(), [name](const hldb::RefInstance *instance) {
      return boundDefinition(instance) == name;
    });
    if (!named) names.emplace_back(name);
  }
  std::sort(names.begin(), names.end());
  std::string result;
  for (const std::string &name : names) {
    if (!result.empty()) result += ", ";
    result += name;
  }
  return result;
}

}  // namespace

class TopLevelMultipleTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "top_level_multiple.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static std::string allEvents() {
    hlc::EventListener *const listener = m_session->getEventListener();
    std::ostringstream oss;
    for (const Event &event : listener->getEvents()) {
      if (isErrorClass(event)) oss << describeEvent(event);
    }
    return oss.str();
  }

  // The definition of the module named 'name', or nullptr.
  static const hldb::Module *findModule(std::string_view name) {
    if (m_design == nullptr) return nullptr;
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The unelaborated instance 'name' that the definition 'parent' declares, or nullptr.
  static const hldb::RefInstance *findRefInstance(std::string_view parent, std::string_view name) {
    const hldb::Module *const module = findModule(parent);
    return (module == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, module->getRefInstances());
  }

  // The top-level instances (37.5 detail 1); there are some only in an elaborated model.
  static std::vector<const hldb::Module *> topInstances() {
    std::vector<const hldb::Module *> result;
    if ((m_design == nullptr) || (m_design->getTopModules() == nullptr)) return result;
    for (const hldb::Module *module : *m_design->getTopModules()) result.emplace_back(module);
    return result;
  }

  // Instance m1 inside top-level instance top_a, or nullptr.
  static const hldb::Module *findM1() {
    const hldb::Module *const topA = hldb::findByDefName<hldb::Module>("top_a", m_design->getTopModules());
    return (topA == nullptr) ? nullptr : hldb::findByName<hldb::Module>("m1", topA->getModules());
  }
};

TEST_F(TopLevelMultipleTest, CompilesWithoutErrors) { EXPECT_EQ(allEvents(), ""); }

// "mid m1 ();" in top_a and "leaf l1 ();" in mid.
TEST_F(TopLevelMultipleTest, InstantiationsAreBound) {
  EXPECT_EQ(boundDefinition(findRefInstance("top_a", "m1")), std::string_view("mid"));
  EXPECT_EQ(boundDefinition(findRefInstance("mid", "l1")), std::string_view("leaf"));
}

// "Top-level modules are modules that ... do not appear in any module instantiation statement" (23.3.1).
TEST_F(TopLevelMultipleTest, TopAAndTopBAreNeverInstantiated) {
  EXPECT_EQ(neverInstantiated(m_design), "top_a, top_b");
}

TEST_F(TopLevelMultipleTest, TopLevelInstancesAreTopAAndTopB) {
  ASSERT_NE(m_design, nullptr);
  if (!m_design->getElaborated()) GTEST_SKIP() << kNotElaborated;
  EXPECT_EQ(namesOf(topInstances(), true), "top_a, top_b");
}

TEST_F(TopLevelMultipleTest, TopAHoldsInstanceM1OfMid) {
  ASSERT_NE(m_design, nullptr);
  if (!m_design->getElaborated()) GTEST_SKIP() << kNotElaborated;
  const hldb::Module *const topA = hldb::findByDefName<hldb::Module>("top_a", m_design->getTopModules());
  ASSERT_NE(topA, nullptr) << "top-level instances: " << namesOf(topInstances(), true);
  const std::vector<const hldb::Module *> children = toVector(topA->getModules());
  const hldb::Module *const m1 = findNamed(children, "m1");
  ASSERT_NE(m1, nullptr) << "instances in top_a: " << namesOf(children, false);
  EXPECT_EQ(m1->getDefName(), std::string_view("mid"));
}

TEST_F(TopLevelMultipleTest, M1IsNotATopModule) {
  ASSERT_NE(m_design, nullptr);
  if (!m_design->getElaborated()) GTEST_SKIP() << kNotElaborated;
  const hldb::Module *const m1 = findM1();
  ASSERT_NE(m1, nullptr);
  EXPECT_FALSE(m1->getTopModule());
}

TEST_F(TopLevelMultipleTest, M1HoldsInstanceL1OfLeaf) {
  ASSERT_NE(m_design, nullptr);
  if (!m_design->getElaborated()) GTEST_SKIP() << kNotElaborated;
  const hldb::Module *const m1 = findM1();
  ASSERT_NE(m1, nullptr);
  const std::vector<const hldb::Module *> children = toVector(m1->getModules());
  const hldb::Module *const l1 = findNamed(children, "l1");
  ASSERT_NE(l1, nullptr) << "instances in m1: " << namesOf(children, false);
  EXPECT_EQ(l1->getDefName(), std::string_view("leaf"));
}

TEST_F(TopLevelMultipleTest, L1InstancePathIsTopAM1L1) {
  ASSERT_NE(m_design, nullptr);
  if (!m_design->getElaborated()) GTEST_SKIP() << kNotElaborated;
  const hldb::Module *const m1 = findM1();
  ASSERT_NE(m1, nullptr);
  const hldb::Module *const l1 = hldb::findByName<hldb::Module>("l1", m1->getModules());
  ASSERT_NE(l1, nullptr);
  EXPECT_EQ(instancePath(l1), "top_a.m1.l1");
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
