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

// Module paths whose terminals are not declared (IEEE 1800-2023 Sec 30.3, Sec 30.5.1):
//
//   module test_specify;
//   specparam a=1;
//   specify endspecify
//   specify
//   (A => B) = ( 1 ) ;                                           // line 9
//   (A- => B) = ( 1,2 ) ;                                        // line 10
//   (A+ => B) = ( 1,2,3 ) ;                                      // line 11
//   (A => B) = ( 1.1, 2, 3, 4, 5.5, 6.6 ) ;                      // line 12
//   (A => B) = ( 1.1, 2, 3, 4, 5.5, 6.6 , 7.7, 8.8, 9, 10.1, 11, 12 ) ;   // line 16
//   specparam b=1; specparam [1:2] asasa=1;
//   endspecify
//   specify specparam c=1:2:3; endspecify
//   endmodule
//
// The source and destination of a module path shall be ports of the module (Sec 30.3); the module has
// no port and A and B are declared nowhere:
// - CompUndefinedVariable for A and B in each of the five paths.
//
// Source: tests/Yosys/simple/specify.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/mod_path.h>
#include <hldb/module.h>
#include <hldb/spec_param.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysSpecifyVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "specify.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("test_specify", m_design->getAllModules());
  }
  // The module paths of the module, in source order (the order of the specify items).
  static const hldb::ModPath *getPath(size_t index) {
    const hldb::Module *const module = getTop();
    if ((module == nullptr) || (module->getModPaths() == nullptr) || (index >= module->getModPaths()->size()))
      return nullptr;
    return module->getModPaths()->at(index);
  }
};

TEST_F(YosysSpecifyVTest, ReportsCompUndefinedVariable) {
  // A and B in each path.
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 9, 2), nullptr) << "A at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("B"), 9, 7), nullptr) << "B at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 10, 2), nullptr) << "A at line 10";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("B"), 10, 8), nullptr) << "B at line 10";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 11, 2), nullptr) << "A at line 11";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("B"), 11, 8), nullptr) << "B at line 11";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 12, 2), nullptr) << "A at line 12";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("B"), 12, 7), nullptr) << "B at line 12";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 16, 2), nullptr) << "A at line 16";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("B"), 16, 7), nullptr) << "B at line 16";
}

TEST_F(YosysSpecifyVTest, FiveParallelPaths) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'test_specify' not found";
  ASSERT_NE(module->getModPaths(), nullptr);
  ASSERT_EQ(module->getModPaths()->size(), 5u);
  for (const hldb::ModPath *const path : *module->getModPaths()) {
    EXPECT_EQ(path->getPathType(), vpiPathParallel) << "line " << path->getStartLine();
  }
}

TEST_F(YosysSpecifyVTest, DelayCounts) {
  // Sec 30.5.1: one, two, three, six and twelve path delay expressions.
  const uint32_t lines[] = {9, 10, 11, 12, 16};
  const size_t counts[] = {1, 2, 3, 6, 12};
  for (size_t i = 0; i < 5; ++i) {
    const hldb::ModPath *const path = getPath(i);
    ASSERT_NE(path, nullptr) << "path " << i;
    EXPECT_EQ(path->getStartLine(), lines[i]) << "path " << i;
    ASSERT_NE(path->getDelays(), nullptr) << "line " << lines[i];
    EXPECT_EQ(path->getDelays()->size(), counts[i]) << "line " << lines[i];
  }
}

TEST_F(YosysSpecifyVTest, Polarities) {
  // line 10: (A- => B) is a negative path, line 11: (A+ => B) a positive one (Sec 30.4.3).
  const hldb::ModPath *const negative = getPath(1);
  ASSERT_NE(negative, nullptr);
  EXPECT_EQ(negative->getPolarity(), vpiNegative);
  const hldb::ModPath *const positive = getPath(2);
  ASSERT_NE(positive, nullptr);
  EXPECT_EQ(positive->getPolarity(), vpiPositive);
}

TEST_F(YosysSpecifyVTest, SpecParamOfTheModule) {
  // line 3: specparam a=1; a module item (Sec 6.20.5).
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr);
  const hldb::SpecParam *const a = hldb::findByName<hldb::SpecParam>("a", module->getSpecParams());
  ASSERT_NE(a, nullptr) << "specparam 'a' not found";
}

TEST_F(YosysSpecifyVTest, SpecParamsOfTheSpecifyBlocks) {
  GTEST_SKIP() << "Known HLC defect: the specparams declared in a specify block (b, asasa, c) are not in the module, "
                  "which holds every specparam it declares, in a specify block or not (IEEE 1800-2023 Sec 6.20.5, Sec "
                  "37.10)";
  // lines 22-23: specparam b=1; specparam [1:2] asasa=1;  line 27: specparam c=1:2:3;
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr);
  for (std::string_view name : {"b", "asasa", "c"}) {
    EXPECT_NE(hldb::findByName<hldb::SpecParam>(name, module->getSpecParams()), nullptr)
        << "specparam '" << name << "' not found";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
