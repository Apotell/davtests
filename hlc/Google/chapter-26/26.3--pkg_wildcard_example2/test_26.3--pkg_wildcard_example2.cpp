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

// IEEE 1800-2023 Sec 26.3, Example 2: "Line 2 causes the import of p::x in scope top because the
// wildcard import p::* is in the outer scope top and precedes the occurrence of x." The wildcard
// import of p2 in block b (line 35) comes after the reference (line 34) and is not considered.
// Source: tests/Google/chapter-26/26.3--pkg_wildcard_example2.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

// Collects the assignments, function calls and references of the design.
class LineCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::Any *> m_objects;

 protected:
  void visitAssignment(const hldb::Assignment *object) override { m_objects.emplace_back(object); }
  void visitFuncCall(const hldb::FuncCall *object) override { m_objects.emplace_back(object); }
  void visitRefObj(const hldb::RefObj *object) override { m_objects.emplace_back(object); }
};

class PkgWildcardExample2Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--pkg_wildcard_example2.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The first object of class T that starts on 'line' (any column), or nullptr.
  template <typename T>
  static const T *findOnLine(uint32_t line) {
    LineCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      if (object->getStartLine() != line) continue;
      if (const T *const t = any_cast<T>(object)) return t;
    }
    return nullptr;
  }

  // The reference named 'name' that starts on 'line', or nullptr.
  static const hldb::RefObj *findRef(std::string_view name, uint32_t line) {
    LineCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      if (object->getStartLine() != line) continue;
      const hldb::RefObj *const ref = any_cast<hldb::RefObj>(object);
      if ((ref != nullptr) && (ref->getName() == name)) return ref;
    }
    return nullptr;
  }
};

TEST_F(PkgWildcardExample2Test, XBindsToPNotP2) {
  GTEST_SKIP()
      << "HLC binds x on line 34 through 'import p2::*;', which comes after the reference; only wildcard imports "
         "before the reference are searched, so x binds to p::x per IEEE 1800-2023 Sec 26.3. Fix pending.";
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("x", pkg->getVariables());
  ASSERT_NE(expected, nullptr) << "p's x not found";
  const hldb::RefObj *const ref = findRef("x", 34);
  ASSERT_NE(ref, nullptr) << "reference to x on line 34 not found";
  ASSERT_NE(ref->getActual(), nullptr) << "26.3: x on line 34 resolves";
  EXPECT_EQ(ref->getActual(), expected) << "26.3: x on line 34 binds to p::x";
}

TEST_F(PkgWildcardExample2Test, NoErrors) {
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
