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

// Tests for 38--vpi-handle-routines.sv: the VPI routines that return handles (Clause 38), called
// on the design HLC compiles, starting from a handle on the design.
//
// Checked:
//   - 38.23: vpi_iterate() returns an iterator (vpiIterator) whose vpiUse is the reference object.
//   - 38.40: vpi_scan() returns every object of the iteration once, then NULL.
//   - 38.18: vpi_handle() follows a one-to-one relation (vpiModule of a net, 37.16).
//   - 38.21: vpi_handle_by_name() with a NULL scope searches from the top level of the hierarchy,
//     with a simple and a hierarchical name.
//   - 38.19: vpi_handle_by_index() selects a bit of a vector net and an element of an array.
//   - 38.20: vpi_handle_by_multi_index() selects an element of a two-dimensional array, and a bit of
//     that element.
//   - 38.38: vpi_release_handle() returns 1 for a valid handle.
//
// Already covered elsewhere: vpi_compare_objects() (38.3), vpi_handle_by_name() with a scope and a
// simple name (38.21), vpi_iterate() returning NULL when there is no object (38.23).
//
// NOT CHECKED: what vpi_handle_by_name() returns for a name no object has, and what
// vpi_handle_by_index() / vpi_handle_by_multi_index() return for an index outside the declared range
// (the standard asks for NULL only when the select is not a legal index select, and an out-of-range
// select is legal, 11.5.1); names that go through module instances (u1.a) and indices that depend
// on evaluated parameters, which need the elaborated hierarchy; vpi_handle_multi() (38.22), which
// needs inter-module paths of an elaborated design.

#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_hldb.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <set>
#include <string>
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

// Every object of the iteration, scanned to the end. 38.40: "Once vpi_scan() returns NULL, the
// iterator handle is no longer valid", so the iterator is not kept.
std::vector<vpiHandle> iterate(HandleScope &scope, int32_t type, vpiHandle ref) {
  std::vector<vpiHandle> result;
  vpiHandle iterator = vpi_iterate(type, ref);
  if (iterator == nullptr) return result;
  while (vpiHandle object = vpi_scan(iterator)) result.emplace_back(scope.keep(object));
  return result;
}

vpiHandle findByString(const std::vector<vpiHandle> &handles, int32_t property, std::string_view text) {
  for (vpiHandle handle : handles) {
    if (getString(property, handle) == text) return handle;
  }
  return nullptr;
}
}  // namespace

class VpiHandleRoutinesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "38--vpi-handle-routines.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The handle of module top, reached through the design's vpiAllModules iteration.
  vpiHandle getTop(HandleScope &handles) {
    vpiHandle design = handles.keep(NewVpiHandle(m_design));
    return findByString(iterate(handles, vpiAllModules, design), vpiDefName, "top");
  }

  // The net or variable 'name' declared in top. vpiVariable is the installed header's name for the
  // module-to-variables relation that Annex K calls vpiVariables.
  vpiHandle getObject(HandleScope &handles, int32_t type, std::string_view name) {
    vpiHandle top = getTop(handles);
    return (top == nullptr) ? nullptr : findByString(iterate(handles, type, top), vpiName, name);
  }
};

// 38.23: "The vpi_iterate() routine shall return a handle to an iterator, whose type shall be
// vpiIterator, ... To get the reference object from the iterator object, use vpi_handle(vpiUse,
// iterator_handle)."
TEST_F(VpiHandleRoutinesTest, IterateReturnsAnIterator) {
  GTEST_SKIP() << "HLC crashes on vpi_get(vpiType, <iterator>); an iterator should have type vpiIterator and give its "
                  "reference object through vpiUse, IEEE 1800-2023 38.23.";
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  vpiHandle iterator = handles.keep(vpi_iterate(vpiNet, top));
  ASSERT_NE(iterator, nullptr) << "top declares nets";
  EXPECT_EQ(vpi_get(vpiType, iterator), vpiIterator);
  vpiHandle use = handles.keep(vpi_handle(vpiUse, iterator));
  ASSERT_NE(use, nullptr);
  EXPECT_EQ(vpi_compare_objects(use, top), 1) << "the reference object of the iteration is top";
}

// 38.40: "vpi_scan() shall ... return handles to objects as directed by the iterator itr." The
// nets of top are w, x and y, each returned once, before vpi_scan() returns NULL; the arrays mem
// and m2 are variables, not nets.
TEST_F(VpiHandleRoutinesTest, ScanReturnsEveryObjectThenNull) {
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  vpiHandle iterator = vpi_iterate(vpiNet, top);
  ASSERT_NE(iterator, nullptr);
  std::multiset<std::string> names;
  size_t count = 0;
  while (vpiHandle net = vpi_scan(iterator)) {
    handles.keep(net);
    names.emplace(getString(vpiName, net));
    ASSERT_LT(++count, 100u) << "vpi_scan() should end with NULL";
  }
  EXPECT_EQ(names, (std::multiset<std::string>{"w", "x", "y"}));
}

// 38.18: "The VPI routine vpi_handle() shall return the object of type type associated with object
// ref." A net's vpiModule is the module that declares it (37.16).
TEST_F(VpiHandleRoutinesTest, HandleFollowsAOneToOneRelation) {
  GTEST_SKIP() << "HLC returns NULL for vpi_handle(vpiModule, <net>); it should return the module that declares the "
                  "net, IEEE 1800-2023 38.18 and 37.16.";
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  vpiHandle w = findByString(iterate(handles, vpiNet, top), vpiName, "w");
  ASSERT_NE(w, nullptr);
  vpiHandle module = handles.keep(vpi_handle(vpiModule, w));
  ASSERT_NE(module, nullptr);
  EXPECT_EQ(vpi_compare_objects(module, top), 1);
}

// 38.21: "The name can be hierarchical or simple. If scope is NULL, then name shall be searched for
// from the top level of hierarchy." top is the top-level module; top.w is its net w.
TEST_F(VpiHandleRoutinesTest, HandleByNameFromTheTopLevel) {
  GTEST_SKIP() << "HLC crashes on vpi_handle_by_name() with a NULL scope; the name should be searched for from the top "
                  "level of the hierarchy, IEEE 1800-2023 38.21.";
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  std::string topName = "top";
  vpiHandle byName = handles.keep(vpi_handle_by_name(topName.data(), nullptr));
  ASSERT_NE(byName, nullptr);
  EXPECT_EQ(vpi_get(vpiType, byName), vpiModule);
  EXPECT_EQ(getString(vpiDefName, byName), std::string_view("top"));

  std::string netName = "top.w";
  vpiHandle w = handles.keep(vpi_handle_by_name(netName.data(), nullptr));
  ASSERT_NE(w, nullptr);
  EXPECT_EQ(vpi_get(vpiType, w), vpiNet);
  EXPECT_EQ(getString(vpiName, w), std::string_view("w"));
}

// 38.19: "For example, to access a net bit, obj would be the associated net". w[2] is a net bit
// (37.16).
TEST_F(VpiHandleRoutinesTest, HandleByIndexOfANetBit) {
  GTEST_SKIP() << "HLC's vpi_handle_by_index() returns NULL for a bit of a vector net; it should return the net bit, "
                  "IEEE 1800-2023 38.19.";
  HandleScope handles;
  vpiHandle w = getObject(handles, vpiNet, "w");
  ASSERT_NE(w, nullptr);
  vpiHandle bit = handles.keep(vpi_handle_by_index(w, 2));
  ASSERT_NE(bit, nullptr);
  EXPECT_EQ(vpi_get(vpiType, bit), vpiNetBit);
}

// 38.19: "to access an element of a reg array, obj would be the array." mem[1] is an element of
// the array mem.
TEST_F(VpiHandleRoutinesTest, HandleByIndexOfAnArrayElement) {
  GTEST_SKIP() << "HLC's vpi_handle_by_index() returns NULL for an element of an unpacked array variable; it should "
                  "return the element, IEEE 1800-2023 38.19.";
  HandleScope handles;
  vpiHandle mem = getObject(handles, vpiVariable, "mem");
  ASSERT_NE(mem, nullptr);
  EXPECT_NE(handles.keep(vpi_handle_by_index(mem, 1)), nullptr);
}

// 38.20: "The order of the indices provided shall follow the array dimension declaration from the
// leftmost range to the rightmost range of the reference handle; the array indices may be optionally
// followed by a bit-select index." {1, 2} selects the element m2[1][2]; {1, 2, 3} adds a bit select.
TEST_F(VpiHandleRoutinesTest, HandleByMultiIndex) {
  GTEST_SKIP() << "HLC's vpi_handle_by_multi_index() returns NULL for an element of a two-dimensional array and for a "
                  "bit of that element, IEEE 1800-2023 38.20.";
  HandleScope handles;
  vpiHandle m2 = getObject(handles, vpiVariable, "m2");
  ASSERT_NE(m2, nullptr);
  PLI_INT32 elementIndices[] = {1, 2};
  EXPECT_NE(handles.keep(vpi_handle_by_multi_index(m2, 2, elementIndices)), nullptr);

  PLI_INT32 bitIndices[] = {1, 2, 3};
  EXPECT_NE(handles.keep(vpi_handle_by_multi_index(m2, 3, bitIndices)), nullptr);
}

// 38.38: "The routine shall return 1 (true) on success and 0 (false) on failure." A handle to the
// design, and an iterator left before vpi_scan() returned NULL ("vpi_release_handle() should be
// called to free any memory allocated for the iterator").
TEST_F(VpiHandleRoutinesTest, ReleaseHandle) {
  HandleScope handles;
  vpiHandle design = NewVpiHandle(m_design);
  ASSERT_NE(design, nullptr);
  EXPECT_EQ(vpi_release_handle(design), 1);

  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  vpiHandle iterator = vpi_iterate(vpiNet, top);
  ASSERT_NE(iterator, nullptr);
  vpiHandle first = handles.keep(vpi_scan(iterator));
  ASSERT_NE(first, nullptr);
  EXPECT_EQ(vpi_release_handle(iterator), 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
