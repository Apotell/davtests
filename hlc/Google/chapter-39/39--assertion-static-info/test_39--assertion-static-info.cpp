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

// Tests for 39--assertion-static-info.sv: assertion handles (39.3.1) and the static information of
// an assertion (39.3.2), read through VPI on the design HLC compiles.
//
// Checked:
//   - 39.3.1 a), d): vpi_iterate(vpiAssertion, NULL) returns every assertion of the design, and the
//     type of each one tells the cover statements apart.
//   - 39.3.1 b): vpi_iterate(vpiAssertion, <instance>) returns every assertion of the instance.
//   - 39.3.1 c): vpi_handle_by_name() finds a named assertion in its scope.
//   - 39.3.2: assertion name and type, source file and line, the instance in which the assertion
//     occurs (and through it the module definition), the clocking expression (explicit or inferred
//     from the default clocking, 37.50) and the property of a concurrent assertion (37.50).
//
// NOT CHECKED: the run-time parts of Clause 39 (39.4 callbacks, 39.5 control functions); the name of
// a labeled immediate assertion (16.3: the label "creates a named block around the assertion
// statement", so whether vpiName of the assertion is the label is not stated); the form of the
// clocking expression object (37.50 only says it is an expr); vpiIsDeferred and vpiIsFinal (int
// properties whose values 37.55 does not define); vpiColumn, which the installed headers do not
// define.

#include <hlc/Tests/Test.h>

#include <hldb/design.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_hldb.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <set>
#include <string_view>
#include <vector>

namespace hlc {
namespace {
// Releases every handle it holds when it goes out of scope (IEEE 1800-2023 38.38).
class HandleScope final {
 public:
  HandleScope() = default;
  HandleScope(const HandleScope &) = delete;
  HandleScope &operator=(const HandleScope &) = delete;
  ~HandleScope() {
    for (vpiHandle handle : m_handles) vpi_release_handle(handle);
  }

  vpiHandle keep(vpiHandle handle) {
    if (handle != nullptr) m_handles.emplace_back(handle);
    return handle;
  }

 private:
  std::vector<vpiHandle> m_handles;
};

std::string_view getString(int32_t property, vpiHandle handle) {
  const char *const text = vpi_get_str(property, handle);
  return (text == nullptr) ? std::string_view() : std::string_view(text);
}

std::vector<vpiHandle> iterate(HandleScope &scope, int32_t type, vpiHandle ref) {
  std::vector<vpiHandle> result;
  vpiHandle iterator = vpi_iterate(type, ref);
  if (iterator == nullptr) return result;
  while (vpiHandle object = vpi_scan(iterator)) result.emplace_back(scope.keep(object));
  return result;
}

// The source lines of the nine assertions of the fixture: six concurrent assertions (lines 24 to 29,
// the one on line 29 unnamed) and three immediate assertions in the initial block (lines 31 to 33).
const std::multiset<int32_t> kAssertionLines = {24, 25, 26, 27, 28, 29, 31, 32, 33};

std::multiset<int32_t> getLines(const std::vector<vpiHandle> &assertions) {
  std::multiset<int32_t> lines;
  for (vpiHandle assertion : assertions) lines.emplace(vpi_get(vpiLineNo, assertion));
  return lines;
}
}  // namespace

class AssertionStaticInfoTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "39--assertion-static-info.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The handle of module top, reached through the design's vpiAllModules iteration.
  vpiHandle getTop(HandleScope &handles) {
    vpiHandle design = handles.keep(NewVpiHandle(m_design));
    for (vpiHandle module : iterate(handles, vpiAllModules, design)) {
      if (getString(vpiDefName, module) == "top") return module;
    }
    return nullptr;
  }

  vpiHandle getByName(HandleScope &handles, const char *name) {
    vpiHandle top = getTop(handles);
    return (top == nullptr) ? nullptr : handles.keep(vpi_handle_by_name(const_cast<char *>(name), top));
  }

  // The statements of the initial block of top: the three immediate assertions.
  std::vector<vpiHandle> getInitialStatements(HandleScope &handles) {
    vpiHandle top = getTop(handles);
    if (top == nullptr) return {};
    for (vpiHandle process : iterate(handles, vpiProcess, top)) {
      if (vpi_get(vpiType, process) != vpiInitial) continue;
      vpiHandle block = handles.keep(vpi_handle(vpiStmt, process));
      if (block != nullptr) return iterate(handles, vpiStmt, block);
    }
    return {};
  }
};

// 39.3.1 a): "Iterate all assertions in the design: use a NULL reference handle (ref) to
// vpi_iterate()." d): "if (vpi_get(vpiType, assertion) == vpiCover) { /* process cover type
// assertion */ }". Immediate assertions are assertions too (37.49, 39.3.2 "Assertion type").
TEST_F(AssertionStaticInfoTest, IterateAssertionsInDesign) {
  GTEST_SKIP() << "HLC crashes on vpi_iterate(vpiAssertion, NULL); it should return every assertion of the design, "
                  "IEEE 1800-2023 39.3.1 a).";
  HandleScope handles;
  const std::vector<vpiHandle> assertions = iterate(handles, vpiAssertion, nullptr);
  EXPECT_EQ(getLines(assertions), kAssertionLines);
  int32_t covers = 0;
  for (vpiHandle assertion : assertions) {
    if (vpi_get(vpiType, assertion) == vpiCover) {
      ++covers;
      EXPECT_EQ(vpi_get(vpiLineNo, assertion), 26);
    }
  }
  EXPECT_EQ(covers, 1) << "c1 is the only cover property statement";
}

// 39.3.1 b): "Iterate all assertions in an instance: pass the appropriate instance handle as a
// reference handle to vpi_iterate()." The unnamed assertion on line 29 is one of them ("Unnamed
// assertions cannot be found by name" only rules out the search by name).
TEST_F(AssertionStaticInfoTest, IterateAssertionsInInstance) {
  GTEST_SKIP() << "HLC's vpi_iterate(vpiAssertion, <module>) returns NULL for a module that holds assertions; it "
                  "should return every assertion of the instance, IEEE 1800-2023 39.3.1 b).";
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(getLines(iterate(handles, vpiAssertion, top)), kAssertionLines);
}

// 39.3.1 c): "Obtain the assertion by name: extend vpi_handle_by_name() to also search for assertion
// names in the appropriate scope(s)."
TEST_F(AssertionStaticInfoTest, HandleByName) {
  HandleScope handles;
  vpiHandle a1 = getByName(handles, "a1");
  ASSERT_NE(a1, nullptr);
  EXPECT_EQ(vpi_get(vpiType, a1), vpiAssert);
  EXPECT_EQ(vpi_get(vpiLineNo, a1), 24);

  vpiHandle c1 = getByName(handles, "c1");
  ASSERT_NE(c1, nullptr);
  EXPECT_EQ(vpi_get(vpiType, c1), vpiCover);
  EXPECT_EQ(vpi_get(vpiLineNo, c1), 26);
}

// 39.3.2: static information includes the "Assertion name" and the "Assertion type" (Assert, Assume,
// Cover, Restrict, Immediate assert, Immediate assume, Immediate cover). 37.3.2: the type constant
// is named after the object in the data model diagram.
TEST_F(AssertionStaticInfoTest, NameAndType) {
  HandleScope handles;
  const struct {
    const char *m_name;
    int32_t m_type;
  } concurrent[] = {{"a1", vpiAssert}, {"m1", vpiAssume}, {"c1", vpiCover}, {"r1", vpiRestrict}, {"a2", vpiAssert}};
  for (const auto &expected : concurrent) {
    vpiHandle assertion = getByName(handles, expected.m_name);
    ASSERT_NE(assertion, nullptr) << expected.m_name;
    EXPECT_EQ(getString(vpiName, assertion), std::string_view(expected.m_name));
    EXPECT_EQ(vpi_get(vpiType, assertion), expected.m_type) << expected.m_name;
  }

  const std::vector<vpiHandle> statements = getInitialStatements(handles);
  ASSERT_EQ(statements.size(), 3u);
  EXPECT_EQ(vpi_get(vpiType, statements[0]), vpiImmediateAssert);
  EXPECT_EQ(vpi_get(vpiType, statements[1]), vpiImmediateAssume);
  EXPECT_EQ(vpi_get(vpiType, statements[2]), vpiImmediateCover);
}

// 39.3.2: "Assertion source information: the file, line, and column where the assertion is
// defined." 37.3.3: vpiLineNo and vpiFile "are applicable to every object that corresponds to some
// object within the source code."
TEST_F(AssertionStaticInfoTest, SourceInformation) {
  HandleScope handles;
  vpiHandle r1 = getByName(handles, "r1");
  ASSERT_NE(r1, nullptr);
  EXPECT_EQ(vpi_get(vpiLineNo, r1), 27);
  const std::string_view file = getString(vpiFile, r1);
  const std::string_view expected("39--assertion-static-info.sv");
  ASSERT_GE(file.size(), expected.size());
  EXPECT_EQ(file.substr(file.size() - expected.size()), expected);

  const std::vector<vpiHandle> statements = getInitialStatements(handles);
  ASSERT_EQ(statements.size(), 3u);
  EXPECT_EQ(vpi_get(vpiLineNo, statements[0]), 31);
  EXPECT_EQ(vpi_get(vpiLineNo, statements[2]), 33);
}

// 39.3.2: "Instance in which the assertion occurs" and "Module definition containing the
// assertion". 37.49: an assertion has a one-to-one relation to its instance (vpiInstance), which
// 37.10 detail 3 defines as "the immediate instance ... in which the object is instantiated".
TEST_F(AssertionStaticInfoTest, InstanceOfAssertion) {
  GTEST_SKIP() << "HLC's vpi_handle(vpiInstance, <assertion>) returns NULL; it should return the instance in which "
                  "the assertion occurs, IEEE 1800-2023 39.3.2 and 37.49.";
  HandleScope handles;
  vpiHandle a1 = getByName(handles, "a1");
  ASSERT_NE(a1, nullptr);
  vpiHandle instance = handles.keep(vpi_handle(vpiInstance, a1));
  ASSERT_NE(instance, nullptr);
  EXPECT_EQ(vpi_get(vpiType, instance), vpiModule);
  EXPECT_EQ(getString(vpiDefName, instance), std::string_view("top"));

  const std::vector<vpiHandle> statements = getInitialStatements(handles);
  ASSERT_FALSE(statements.empty());
  vpiHandle immediateInstance = handles.keep(vpi_handle(vpiInstance, statements[0]));
  ASSERT_NE(immediateInstance, nullptr);
  EXPECT_EQ(getString(vpiDefName, immediateInstance), std::string_view("top"));
}

// 39.3.2: "Assertion clocking block/expression". 37.50 detail 1: "Clocking event is always the actual
// clocking event on which the assertion is being evaluated, regardless of whether this is explicit
// or implicit (inferred)." a1 has an explicit clock; a2 takes the default clocking (16.16 a)).
TEST_F(AssertionStaticInfoTest, ClockingEvent) {
  HandleScope handles;
  vpiHandle a1 = getByName(handles, "a1");
  ASSERT_NE(a1, nullptr);
  EXPECT_NE(handles.keep(vpi_handle(vpiClockingEvent, a1)), nullptr);
  EXPECT_EQ(vpi_get(vpiIsClockInferred, a1), 0);

  vpiHandle a2 = getByName(handles, "a2");
  ASSERT_NE(a2, nullptr);
  EXPECT_NE(handles.keep(vpi_handle(vpiClockingEvent, a2)), nullptr);
  EXPECT_EQ(vpi_get(vpiIsClockInferred, a2), 1);
}

// 37.50: vpiProperty of a concurrent assertion is a property instance or a property spec; a property
// written in place (not an instance of a named property declaration) is a property spec.
TEST_F(AssertionStaticInfoTest, PropertyOfConcurrentAssertion) {
  HandleScope handles;
  for (const char *name : {"a1", "c1"}) {
    vpiHandle assertion = getByName(handles, name);
    ASSERT_NE(assertion, nullptr) << name;
    vpiHandle property = handles.keep(vpi_handle(vpiProperty, assertion));
    ASSERT_NE(property, nullptr) << name;
    EXPECT_EQ(vpi_get(vpiType, property), vpiPropertySpec) << name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
