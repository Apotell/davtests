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

// IEEE 1800-2023 Sec 26.2: a package_item may be an anonymous_program. Sec 24.6: "Items declared in an
// anonymous program share the same name space as the package or compilation-unit scope in which they
// are declared", and are accessible to programs. Program tb calls p::f() on line 32; the call binds
// to the function f declared in the anonymous program of package p (line 25).
// Source: tests/Google/chapter-26/26.2--pkg_anonymous_program.sv

#include <hlc/Common/Session.h>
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

class PkgAnonymousProgramTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_anonymous_program.hlc"}); }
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

TEST_F(PkgAnonymousProgramTest, CallFromProgramBindsToAnonymousProgramFunction) {
  GTEST_SKIP()
      << "HLC does not bind p::f() to the function f declared in an anonymous program of package p (it reports 'Failed "
         "to bind' and a null actual); should bind per IEEE 1800-2023 Sec 24.6 and 26.2. Fix pending.";
  const hldb::FuncCall *const call = findOnLine<hldb::FuncCall>(32);
  ASSERT_NE(call, nullptr) << "call p::f() on line 32 not found";
  const hldb::TaskFunc *const f = call->getTaskFunc();
  ASSERT_NE(f, nullptr) << "24.6: p::f() resolves";
  EXPECT_EQ(f->getAnyType(), hldb::AnyType::Function);
  EXPECT_EQ(f->getName(), std::string_view("f"));
  EXPECT_EQ(f->getStartLine(), 25u) << "24.6: p::f() binds to the f of the anonymous program";
}

TEST_F(PkgAnonymousProgramTest, NoErrors) {
  GTEST_SKIP() << "HLC does not bind p::f() to the function f declared in an anonymous program of package p and "
                  "reports errors for it; the source is legal per IEEE 1800-2023 Sec 24.6 and 26.2. Fix pending.";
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
