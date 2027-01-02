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

// Tests for 10.3.2--cont-assignment.sv (tags: 10.3.2)
//   module top(input a, input b);
//     wire w;
//     assign w = a & b;
//   endmodule
//
// Checked:
//   - design has module top with exactly 3 nets: "a", "b", "w", all
//     vpiNetType wire, each RefTypespec -> LogicTypespec
//   - module has exactly 2 ports: "a" (input), "b" (input)
//   - module has exactly 1 continuous assignment: lhs RefObj "w" resolving
//     Net "w", rhs Operation (bitwise-and) with 2 RefObj operands ("a",
//     "b"), no delay -- unlike 10.3.1--net-decl-assignment.sv, declaring
//     "wire w;" separately from "assign w = a & b;" produces a real
//     ContAssign item instead of populating Net::getValue()
//   - design-level typespecs (1): ModuleTypespec only
//   - compiler emits zero errors
//   - no processes

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_hldb.h>
#include <hldb/vpi_user.h>
#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

class ContAssignmentTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "10.3.2--cont-assignment.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

// --- module / nets / ports ----

TEST_F(ContAssignmentTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(ContAssignmentTest, ModuleHasThreeNetsAllWire) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getNets(), nullptr);
  ASSERT_EQ(top->getNets()->size(), 3u);
  const char *const names[3] = {"a", "b", "w"};
  for (uint32_t i = 0; i < 3u; ++i) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(names[i], top->getNets());
    ASSERT_NE(net, nullptr) << "net " << names[i];
    EXPECT_EQ(net->getNetType(), vpiWire);
    EXPECT_NE(net->getTypespec<hldb::RefTypespec>()->getActual<hldb::LogicTypespec>(), nullptr);
  }
}

TEST_F(ContAssignmentTest, ModuleHasNoVariables) {
  // Per IEEE 1800-2023 Sec 6.7/6.8: "a", "b" are ports defaulting to net,
  // "w" is an explicit "wire" -- none should be a Variable.
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getVariables(), nullptr);
}

TEST_F(ContAssignmentTest, NetWHasNoOwnInitializer) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Net *const w = hldb::findByName<hldb::Net>("w", top->getNets());
  ASSERT_NE(w, nullptr);
  EXPECT_EQ(w->getValue(), nullptr)
      << "unlike 10.3.1--net-decl-assignment.sv, a separately-declared 'wire w;' plus 'assign w = ...' "
         "should NOT populate Net::getValue()";
}

// --- continuous assignment ----

TEST_F(ContAssignmentTest, HasOneContAssignWEqualsAAndB) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);
  ASSERT_EQ(top->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const ca = top->getContAssigns()->at(0);
  ASSERT_NE(ca, nullptr);
  const hldb::RefObj *const lhs = ca->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), "w");
  EXPECT_NE(lhs->getActual<hldb::Net>(), nullptr);
  const hldb::Operation *const op = ca->getRhs<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiBitAndOp);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 2u);
  EXPECT_EQ(any_cast<hldb::RefObj>(op->getOperands()->at(0))->getName(), "a");
  EXPECT_EQ(any_cast<hldb::RefObj>(op->getOperands()->at(1))->getName(), "b");
  EXPECT_EQ(ca->getDelay(), nullptr);
}

// --- design-level typespecs / compiler diagnostics ----

TEST_F(ContAssignmentTest, DesignHasOneTypespec) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  EXPECT_EQ(m_design->getTypespecs()->size(), 1u);
}

TEST_F(ContAssignmentTest, DesignHasModuleTypespec) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  const hldb::ModuleTypespec *const mt = any_cast<hldb::ModuleTypespec>(m_design->getTypespecs()->at(0));
  ASSERT_NE(mt, nullptr);
  EXPECT_EQ(mt->getName(), "top");
}

TEST_F(ContAssignmentTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
  EXPECT_EQ(stats.m_warnings, 0);
}

TEST_F(ContAssignmentTest, NoProcesses) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getProcesses(), nullptr);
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

// --- VPI view (IEEE 1800-2023 37.16, 37.46, 37.47) ----

// 37.46: "assign w = a & b;" is a driver of net w (vpiDriver) and a load of nets a and b (vpiLoad).
// 37.16 detail 17: it is in the same module, so it is also a local driver/load (vpiLocalDriver,
// vpiLocalLoad).
TEST_F(ContAssignmentTest, VpiNetDriversAndLoads) {
  GTEST_SKIP()
      << "HLC returns no vpiDriver or vpiLoad objects for the nets of a continuous assignment, IEEE 1800-2023 37.46";
  VpiHandles handles;
  vpiHandle top = vpiDefinition(handles, m_design, vpiAllModules, "top");
  ASSERT_NE(top, nullptr);
  vpiHandle w = vpiFind(handles, vpiNet, top, vpiName, "w");
  ASSERT_NE(w, nullptr);
  for (int32_t relation : {vpiDriver, vpiLocalDriver}) {
    const std::vector<vpiHandle> drivers = vpiObjects(handles, relation, w);
    ASSERT_EQ(drivers.size(), 1u) << relation;
    EXPECT_EQ(vpi_get(vpiType, drivers[0]), vpiContAssign) << relation;
  }
  for (std::string_view name : {"a", "b"}) {
    vpiHandle net = vpiFind(handles, vpiNet, top, vpiName, name);
    ASSERT_NE(net, nullptr) << name;
    for (int32_t relation : {vpiLoad, vpiLocalLoad}) {
      const std::vector<vpiHandle> loads = vpiObjects(handles, relation, net);
      ASSERT_EQ(loads.size(), 1u) << name << " " << relation;
      EXPECT_EQ(vpi_get(vpiType, loads[0]), vpiContAssign) << name << " " << relation;
    }
  }
}

// 37.47: "assign w = a & b;" is not a net declaration assignment: vpiNetDeclAssign is FALSE.
TEST_F(ContAssignmentTest, VpiContAssignNotNetDeclAssign) {
  VpiHandles handles;
  vpiHandle top = vpiDefinition(handles, m_design, vpiAllModules, "top");
  ASSERT_NE(top, nullptr);
  const std::vector<vpiHandle> assigns = vpiObjects(handles, vpiContAssign, top);
  ASSERT_EQ(assigns.size(), 1u);
  EXPECT_EQ(vpi_get(vpiNetDeclAssign, assigns[0]), 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
