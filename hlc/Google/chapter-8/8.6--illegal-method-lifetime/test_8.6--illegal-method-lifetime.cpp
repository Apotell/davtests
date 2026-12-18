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

// IEEE 1800-2023 Sec 8.6: "It shall be illegal to declare a class method with a static lifetime."
// Sec 8.10 tells the lifetime (task static t2) apart from the static method qualifier (static task
// t1, a static method with automatic lifetime). Reported at the static lifetime keyword of t2 (26),
// f (27), t3 (28, static method and static lifetime) and the out-of-block bodies t5 (35) and g (36,
// Sec 8.24). Each of those methods keeps the static lifetime as written. The static methods t1 and sf
// and the automatic t4 are legal and automatic; the module subroutines mt and mf may have a static
// lifetime (Sec 6.21).
// Source: tests/Google/chapter-8/8.6--illegal-method-lifetime.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/task_func.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class IllegalMethodLifetimeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.6--illegal-method-lifetime.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::TaskFunc *getMethod(std::string_view name) {
    const hldb::Module *const top = getTop();
    const hldb::ClassDefn *const c =
        (top != nullptr) ? hldb::findByDefName<hldb::ClassDefn>("TwoTasks", top->getClassDefns()) : nullptr;
    return (c != nullptr) ? hldb::findByName<hldb::TaskFunc>(name, c->getMethods()) : nullptr;
  }
};

TEST_F(IllegalMethodLifetimeTest, StaticLifetimeOnClassMethodIsReported) {
  EXPECT_NE(findEvent(EventType::CompIllegalMethodLifetime, "t2", 26, 10), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalMethodLifetime, "f", 27, 14), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalMethodLifetime, "t3", 28, 17), nullptr);
}

TEST_F(IllegalMethodLifetimeTest, StaticLifetimeOnOutOfBlockBodyIsReported) {
  EXPECT_NE(findEvent(EventType::CompIllegalMethodLifetime, "t5", 35, 8), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalMethodLifetime, "g", 36, 12), nullptr);
}

TEST_F(IllegalMethodLifetimeTest, IllegalMethodsKeepTheirStaticLifetime) {
  for (std::string_view name : {"t2", "f", "t3", "t5", "g"}) {
    const hldb::TaskFunc *const method = getMethod(name);
    ASSERT_NE(method, nullptr) << "method '" << name << "' not found";
    EXPECT_TRUE(method->getMethod()) << "8.6: '" << name << "' is a class method";
    EXPECT_FALSE(method->getAutomatic()) << "'" << name << "' is declared with a static lifetime";
  }
}

TEST_F(IllegalMethodLifetimeTest, StaticMethodsHaveAutomaticLifetime) {
  for (std::string_view name : {"t1", "sf"}) {
    const hldb::TaskFunc *const method = getMethod(name);
    ASSERT_NE(method, nullptr) << "method '" << name << "' not found";
    EXPECT_TRUE(method->getStaticMethod()) << "8.10: '" << name << "' has the static method qualifier";
    EXPECT_TRUE(method->getAutomatic()) << "8.6: the lifetime of '" << name << "' is automatic";
  }
}

TEST_F(IllegalMethodLifetimeTest, ExplicitAutomaticMethodIsAutomatic) {
  const hldb::TaskFunc *const method = getMethod("t4");
  ASSERT_NE(method, nullptr) << "method 't4' not found";
  EXPECT_FALSE(method->getStaticMethod());
  EXPECT_TRUE(method->getAutomatic());
}

TEST_F(IllegalMethodLifetimeTest, ModuleSubroutinesKeepStaticLifetime) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  for (std::string_view name : {"mt", "mf"}) {
    const hldb::TaskFunc *const tf = hldb::findByName<hldb::TaskFunc>(name, top->getTaskFuncs());
    ASSERT_NE(tf, nullptr) << "subroutine '" << name << "' not found";
    EXPECT_FALSE(tf->getAutomatic()) << "6.21: '" << name << "' is declared with a static lifetime";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
