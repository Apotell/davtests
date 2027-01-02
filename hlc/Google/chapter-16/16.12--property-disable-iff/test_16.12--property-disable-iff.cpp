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

// ============================================================================
// SystemVerilog source under test:
// tests/Google/chapter-16/16.12--property-disable-iff.sv
// ----------------------------------------------------------------------------
// // Copyright (C) 2019-2021  The SymbiFlow Authors.
// //
// // Use of this source code is governed by a ISC-style
// // license that can be found in the LICENSE file or at
// // https://opensource.org/licenses/ISC
// //
// // SPDX-License-Identifier: ISC
//
// /*
// :name: property_disable_iff_min_test
// :description: minimal property disable iff test
// :tags: 16.12
// */
// module top();
//
// logic clk;
// logic a;
// logic b;
// logic c;
//
// assert property ( @(posedge clk) disable iff (a) b |-> c );
//
// endmodule
// ============================================================================
//
// IEEE 1800-2023 construct under test (Sec 16.12, "Declaring properties";
// Sec 16.13, "disable iff"): `assert property (@(posedge clk)
// disable iff (a) b |-> c);` -- a property_spec written entirely inline at
// the assert-property call site (no named "property" declaration this
// time), combining a clocking event, a "disable iff" abort condition, and
// an overlapped implication "b |-> c".
//
// Unlike the sequence-referencing files in the previous chapter-16 batch
// (where the clocking event lived inside a separately declared sequence,
// leaving open whether Assert::getProperty() is a bare reference or a
// PropertySpec), this file writes "@(posedge clk)" directly at the assert
// call, so per the test-writing guide's own mapping ("@(posedge clk) expr
// -> PropertySpec") a PropertySpec is expected here with more confidence.
//
// ----------------------------------------------------------------------------
// CHECKED (this file):
//   - module "top" exists.
//   - `assert property (...)` is reachable via
//     Scope::getConcurrentAssertions(), is an Assert.
//   - Assert::getProperty() is a PropertySpec whose getClockingEvent() is
//     an Operation (opType == vpiPosedgeOp) referencing "clk".
//   - PropertySpec::getDisableCondition() is present and references "a".
//   - PropertySpec::getPropertyExpr() is an Operation with opType ==
//     vpiOverlapImplyOp ("|->"), with two operands referencing "b" and "c".
//
// NOT CHECKED (out of scope; every assertion below states only what IEEE
// 1800-2023 requires -- none of it is based on reading a .log file or any
// other tool-output dump):
//   - The exact operand COUNT/ORDER within each Operation (same open
//     question as the earlier chapter-16 sequence-operator files).
//   - Whether this assert has a pass/else action: the source has neither,
//     so Assert::getElseStmt() is expected null, checked explicitly.
//   - Runtime pass/fail behavior of the assertion cannot be observed: HLC
//     is a compiler/elaborator with no simulation.
// ============================================================================

#include <hldb/Utils.h>
#include <hldb/any_type.h>
#include <hldb/assert_stmt.h>
#include <hldb/concurrent_assertions.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/property_spec.h>
#include <hldb/ref_obj.h>

#include <hlc/Tests/Test.h>
#include <hldb/Module.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_hldb.h>
#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {
namespace {
bool OperandsContainNamedRef(const hldb::Operation *op, std::string_view name) {
  if (op == nullptr || op->getOperands() == nullptr) {
    return false;
  }
  for (const hldb::Any *const operand : *op->getOperands()) {
    if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(operand)) {
      if (ref->getName() == name) {
        return true;
      }
    }
  }
  return false;
}
}  // namespace

class PropertyDisableIffTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "16.12--property-disable-iff.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};
// ... All tests belonging to PropertyDisableIffTest go here!

TEST_F(PropertyDisableIffTest, ModuleTopExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr) << "module 'top' not found";
}

TEST_F(PropertyDisableIffTest, AssertPropertyIsReachable) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  ASSERT_NE(top->getConcurrentAssertions(), nullptr)
      << "'assert property (...)' should be reachable via Scope::getConcurrentAssertions()";
  ASSERT_EQ(top->getConcurrentAssertions()->size(), 1u);

  const hldb::ConcurrentAssertions *const item = top->getConcurrentAssertions()->front();
  ASSERT_NE(item, nullptr);
  const hldb::Assert *const assertProp = any_cast<hldb::Assert>(item);
  ASSERT_NE(assertProp, nullptr) << "'assert property (...)' should be an Assert";
  EXPECT_EQ(assertProp->getElseStmt(), nullptr) << "the source gives no else-clause";
}

TEST_F(PropertyDisableIffTest, PropertySpecHasPosedgeClockingEventAndDisableCondition) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Assert *const assertProp = any_cast<hldb::Assert>(top->getConcurrentAssertions()->front());
  ASSERT_NE(assertProp, nullptr);

  ASSERT_NE(assertProp->getProperty(), nullptr) << "the property_spec is the asserted property and must be present";
  const hldb::PropertySpec *const spec = any_cast<hldb::PropertySpec>(assertProp->getProperty());
  ASSERT_NE(spec, nullptr) << "'@(posedge clk) disable iff (a) b |-> c' should directly be a PropertySpec";

  ASSERT_NE(spec->getClockingEvent(), nullptr) << "'@(posedge clk)' is the clocking event";
  const hldb::Operation *const clockOp = any_cast<hldb::Operation>(spec->getClockingEvent());
  ASSERT_NE(clockOp, nullptr) << "the clocking event should be an Operation";
  EXPECT_EQ(clockOp->getOpType(), vpiPosedgeOp);
  EXPECT_TRUE(OperandsContainNamedRef(clockOp, std::string_view("clk"))) << "the posedge operand should reference 'clk'";

  // IEEE 1800-2023 Sec 37.52: vpiDisableCondition is the expression itself, not an operation over it.
  ASSERT_NE(spec->getDisableCondition(), nullptr) << "'disable iff (a)' should produce a disable condition";
  ASSERT_EQ(spec->getDisableCondition()->getAnyType(), hldb::AnyType::RefObj);
  const hldb::RefObj *const disableRef = spec->getDisableCondition<hldb::RefObj>();
  ASSERT_NE(disableRef, nullptr) << "'a' should be a plain RefObj";
  EXPECT_EQ(disableRef->getName(), std::string_view("a"));
}

TEST_F(PropertyDisableIffTest, PropertyExprIsOverlappedImplicationOfBAndC) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Assert *const assertProp = any_cast<hldb::Assert>(top->getConcurrentAssertions()->front());
  ASSERT_NE(assertProp, nullptr);
  const hldb::PropertySpec *const spec = any_cast<hldb::PropertySpec>(assertProp->getProperty());
  ASSERT_NE(spec, nullptr);

  ASSERT_NE(spec->getPropertyExpr(), nullptr) << "'b |-> c' is the property expression";
  const hldb::Operation *const implyOp = any_cast<hldb::Operation>(spec->getPropertyExpr());
  ASSERT_NE(implyOp, nullptr) << "'|->' should be an Operation";
  EXPECT_EQ(implyOp->getOpType(), vpiOverlapImplyOp) << "'|->' should be vpiOverlapImplyOp";

  ASSERT_NE(implyOp->getOperands(), nullptr);
  ASSERT_EQ(implyOp->getOperands()->size(), 2u) << "'|->' takes exactly two operands";
  EXPECT_TRUE(OperandsContainNamedRef(implyOp, "b")) << "'b' should be an operand of '|->'";
  EXPECT_TRUE(OperandsContainNamedRef(implyOp, "c")) << "'c' should be an operand of '|->'";
}

namespace {
// Releases every VPI handle it holds when it goes out of scope (IEEE 1800-2023 38.36).
class VpiHandles final {
 public:
  VpiHandles() = default;
  VpiHandles(const VpiHandles &) = delete;
  VpiHandles &operator=(const VpiHandles &) = delete;
  ~VpiHandles() {
    for (vpiHandle handle : m_handles) vpi_release_handle(handle);
  }
  vpiHandle keep(vpiHandle handle) {
    if (handle != nullptr) m_handles.emplace_back(handle);
    return handle;
  }

 private:
  std::vector<vpiHandle> m_handles;
};

std::string_view vpiText(int32_t property, vpiHandle handle) {
  const char *const text = vpi_get_str(property, handle);
  return (text == nullptr) ? std::string_view() : std::string_view(text);
}

std::vector<vpiHandle> vpiObjects(VpiHandles &handles, int32_t type, vpiHandle ref) {
  std::vector<vpiHandle> result;
  vpiHandle iterator = vpi_iterate(type, ref);
  if (iterator == nullptr) return result;
  while (vpiHandle object = vpi_scan(iterator)) result.emplace_back(handles.keep(object));
  return result;
}

// The first object of the iteration 'type' of 'ref' whose string 'property' is 'text', or NULL.
vpiHandle vpiFind(VpiHandles &handles, int32_t type, vpiHandle ref, int32_t property, std::string_view text) {
  for (vpiHandle object : vpiObjects(handles, type, ref)) {
    if (vpiText(property, object) == text) return object;
  }
  return nullptr;
}

// The definition 'defName' reached from the design through 'relation' (vpiAllModules, ...).
vpiHandle vpiDefinition(VpiHandles &handles, const hldb::Design *design, int32_t relation, std::string_view defName) {
  return vpiFind(handles, relation, handles.keep(NewVpiHandle(design)), vpiDefName, defName);
}
}  // namespace
namespace {
// The concurrent assertions of module top, in source order, as VPI handles. They are taken from the
// model so that these tests do not depend on vpi_iterate(vpiAssertion, ...) (39.3.1), which is
// tested with Clause 39.
std::vector<vpiHandle> concurrentAssertions(VpiHandles &handles, const hldb::Design *design) {
  std::vector<vpiHandle> result;
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", design->getAllModules());
  if ((top == nullptr) || (top->getConcurrentAssertions() == nullptr)) return result;
  for (const hldb::ConcurrentAssertions *assertion : *top->getConcurrentAssertions()) {
    result.emplace_back(handles.keep(NewVpiHandle(assertion)));
  }
  return result;
}
}  // namespace

// --- VPI view (IEEE 1800-2023 37.50, 37.52) ----

// 37.52: in "assert property (@(posedge clk) disable iff (a) b |-> c);" the property spec has the
// clocking event posedge clk, the vpiDisableCondition a, and the property expr b |-> c, an operation
// of type vpiOverlapImplyOp whose operands are b and c in that order (detail 2).
TEST_F(PropertyDisableIffTest, VpiDisableIffPropertySpec) {
  VpiHandles handles;
  vpiHandle top = vpiDefinition(handles, m_design, vpiAllModules, "top");
  ASSERT_NE(top, nullptr);
  const std::vector<vpiHandle> assertions = concurrentAssertions(handles, m_design);
  ASSERT_EQ(assertions.size(), 1u);
  EXPECT_EQ(vpi_get(vpiType, assertions[0]), vpiAssert);
  vpiHandle spec = handles.keep(vpi_handle(vpiProperty, assertions[0]));
  ASSERT_NE(spec, nullptr);
  EXPECT_EQ(vpi_get(vpiType, spec), vpiPropertySpec);
  vpiHandle event = handles.keep(vpi_handle(vpiClockingEvent, spec));
  ASSERT_NE(event, nullptr);
  EXPECT_EQ(vpi_get(vpiOpType, event), vpiPosedgeOp);
  vpiHandle disable = handles.keep(vpi_handle(vpiDisableCondition, spec));
  ASSERT_NE(disable, nullptr);
  EXPECT_EQ(vpiText(vpiName, disable), std::string_view("a"));
  vpiHandle expr = handles.keep(vpi_handle(vpiPropertyExpr, spec));
  ASSERT_NE(expr, nullptr);
  EXPECT_EQ(vpi_get(vpiOpType, expr), vpiOverlapImplyOp);
  const std::vector<vpiHandle> operands = vpiObjects(handles, vpiOperand, expr);
  ASSERT_EQ(operands.size(), 2u);
  EXPECT_EQ(vpiText(vpiName, operands[0]), std::string_view("b"));
  EXPECT_EQ(vpiText(vpiName, operands[1]), std::string_view("c"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
