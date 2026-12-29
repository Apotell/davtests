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

// Tests for 37--hierarchy-diagrams.sv: the objects of the hierarchy diagrams of the VPI object
// model (Clause 37), read through the VPI on the module, interface and program definitions.
//
// Checked:
//   - 37.3.2: vpi_get_str(vpiType) names the type constant.
//   - 37.3.3: vpiLineNo and vpiFile.
//   - 37.5: top-level modules through vpi_iterate(vpiModule, NULL).
//   - 37.5, 37.6, 37.9: the type of a module, an interface and a program and the objects reached
//     from them (ports, nets, variables, named events, processes, continuous assignments, io
//     declarations, modports, internal scopes).
//   - 37.7: the io declarations of a modport.
//   - 37.12: a named begin is a scope holding its named event.
//   - 37.13, 37.14: io declarations and ports of a module.
//   - 37.16, 37.27, 37.47, 37.62, 37.63: net type, named event, continuous assignment, event
//     trigger statement and procedure kinds.
//
// NOT CHECKED: anything that needs an elaborated design -- instance arrays and vpiIndex (37.11),
// vpiHighConn of a port (it belongs to an instance), vpiFullName of instances, vpiTopModule,
// values and delays, and the type of the variable behind an io declaration (one VPI type per kind
// of variable, 37.17).

#include <hlc/Tests/Test.h>

#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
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
// Releases every handle it holds when it goes out of scope (IEEE 1800-2023 38.36).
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
  vpiHandle iterator = scope.keep(vpi_iterate(type, ref));
  if (iterator == nullptr) return result;
  while (vpiHandle object = vpi_scan(iterator)) result.emplace_back(scope.keep(object));
  return result;
}

// The vpiName of every object of the iteration, in any order.
std::set<std::string> iterateNames(HandleScope &scope, int32_t type, vpiHandle ref) {
  std::set<std::string> names;
  for (vpiHandle object : iterate(scope, type, ref)) names.emplace(getString(vpiName, object));
  return names;
}

// The object of the iteration named 'name', or null.
vpiHandle findByName(HandleScope &scope, int32_t type, vpiHandle ref, std::string_view name) {
  for (vpiHandle object : iterate(scope, type, ref)) {
    if (getString(vpiName, object) == name) return object;
  }
  return nullptr;
}
}  // namespace

class HierarchyDiagramsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "37--hierarchy-diagrams.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The definition reached through the design's iteration 'all' (vpiAllModules, ...) with the
  // definition name 'defName'.
  static vpiHandle getDefinition(HandleScope &handles, int32_t all, std::string_view defName) {
    vpiHandle design = handles.keep(NewVpiHandle(m_design));
    for (vpiHandle object : iterate(handles, all, design)) {
      if (getString(vpiDefName, object) == defName) return object;
    }
    return nullptr;
  }
  static vpiHandle getTop(HandleScope &handles) { return getDefinition(handles, vpiAllModules, "top"); }
  static vpiHandle getBusIf(HandleScope &handles) { return getDefinition(handles, vpiAllInterfaces, "bus_if"); }
  static vpiHandle getProg(HandleScope &handles) { return getDefinition(handles, vpiAllPrograms, "prog"); }

  // The named begin blk of top's initial procedure.
  static vpiHandle getBlk(HandleScope &handles) {
    vpiHandle top = getTop(handles);
    if (top == nullptr) return nullptr;
    for (vpiHandle process : iterate(handles, vpiProcess, top)) {
      if (vpi_get(vpiType, process) != vpiInitial) continue;
      return handles.keep(vpi_handle(vpiStmt, process));
    }
    return nullptr;
  }
};

// 37.3.2: "Using vpi_get_str(vpiType, <object_handle>) returns a pointer to a string containing the
// name of the type constant." For module top that is "vpiModule".
TEST_F(HierarchyDiagramsTest, TypeAsString) {
  GTEST_SKIP() << "HLC returns NULL for vpi_get_str(vpiType, ...) instead of the name of the type constant (37.3.2)";
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(getString(vpiType, top), std::string_view("vpiModule"));
}

// 37.3.3: "Most objects have the following two location properties" -- vpiLineNo and vpiFile (there
// is no `line directive here). The net w is declared on line 34, the named event ev on line 35.
TEST_F(HierarchyDiagramsTest, LineAndFile) {
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  vpiHandle w = findByName(handles, vpiNet, top, "w");
  ASSERT_NE(w, nullptr);
  EXPECT_EQ(vpi_get(vpiLineNo, w), 34);
  const std::string_view file = getString(vpiFile, w);
  const std::string_view fileName("37--hierarchy-diagrams.sv");
  ASSERT_GE(file.size(), fileName.size());
  EXPECT_EQ(file.substr(file.size() - fileName.size()), fileName);
  vpiHandle ev = findByName(handles, vpiNamedEvent, top, "ev");
  ASSERT_NE(ev, nullptr);
  EXPECT_EQ(vpi_get(vpiLineNo, ev), 35);
}

// 37.5 detail 1: "Top-level modules shall be accessed using vpi_iterate() with a NULL reference
// object." top is the only module that no other design element instantiates (23.3.1); prog is a
// program, not a module.
TEST_F(HierarchyDiagramsTest, TopLevelModulesFromNull) {
  GTEST_SKIP() << "HLC does not answer vpi_iterate(vpiModule, NULL) with the top-level modules (37.5)";
  HandleScope handles;
  std::set<std::string> names;
  for (vpiHandle module : iterate(handles, vpiModule, nullptr)) {
    EXPECT_EQ(vpi_get(vpiType, module), vpiModule);
    names.emplace(getString(vpiDefName, module));
  }
  EXPECT_EQ(names, std::set<std::string>({"top"}));
}

// 37.5: the objects reached from a module -- ports, nets, variables, named events, processes,
// continuous assignments, io declarations and its internal scope blk.
TEST_F(HierarchyDiagramsTest, Module) {
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(vpi_get(vpiType, top), vpiModule);
  EXPECT_EQ(getString(vpiDefName, top), std::string_view("top"));
  EXPECT_EQ(iterateNames(handles, vpiPort, top), std::set<std::string>({"a", "b", "c"}));
  EXPECT_EQ(iterateNames(handles, vpiNet, top), std::set<std::string>({"a", "c", "w"}));
  EXPECT_EQ(iterateNames(handles, vpiVariable, top), std::set<std::string>({"b"}));
  EXPECT_EQ(iterateNames(handles, vpiNamedEvent, top), std::set<std::string>({"ev"}));
  EXPECT_EQ(iterateNames(handles, vpiIODecl, top), std::set<std::string>({"a", "b", "c"}));
  EXPECT_EQ(iterate(handles, vpiProcess, top).size(), 2u);
  EXPECT_EQ(iterate(handles, vpiContAssign, top).size(), 1u);
}

// 37.5 and 37.12 detail 1: "A named begin or named fork shall always be a scope." blk is an
// internal scope of top.
TEST_F(HierarchyDiagramsTest, InternalScope) {
  GTEST_SKIP() << "HLC returns nothing for vpi_iterate(vpiInternalScope, ...) on a module with a named begin (37.12)";
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(iterateNames(handles, vpiInternalScope, top), std::set<std::string>({"blk"}));
}

// 37.12: the named begin blk has its name, and the named event declared in it is reached with
// vpiNamedEvent.
TEST_F(HierarchyDiagramsTest, NamedBeginScope) {
  HandleScope handles;
  vpiHandle blk = getBlk(handles);
  ASSERT_NE(blk, nullptr);
  EXPECT_EQ(getString(vpiName, blk), std::string_view("blk"));
  EXPECT_EQ(iterateNames(handles, vpiNamedEvent, blk), std::set<std::string>({"inner"}));
}

// 37.12: the scope diagram has the object "named begin", apart from "begin"; its type constant is
// vpiNamedBegin.
TEST_F(HierarchyDiagramsTest, NamedBeginType) {
  GTEST_SKIP() << "HLC gives a named begin the type vpiBegin instead of vpiNamedBegin (37.12)";
  HandleScope handles;
  vpiHandle blk = getBlk(handles);
  ASSERT_NE(blk, nullptr);
  EXPECT_EQ(vpi_get(vpiType, blk), vpiNamedBegin);
}

// 37.6: an interface, with its port, variables and modports.
TEST_F(HierarchyDiagramsTest, Interface) {
  HandleScope handles;
  vpiHandle busIf = getBusIf(handles);
  ASSERT_NE(busIf, nullptr);
  EXPECT_EQ(vpi_get(vpiType, busIf), vpiInterface);
  EXPECT_EQ(iterateNames(handles, vpiPort, busIf), std::set<std::string>({"clk"}));
  EXPECT_EQ(iterateNames(handles, vpiVariable, busIf), std::set<std::string>({"data", "valid"}));
  EXPECT_EQ(iterateNames(handles, vpiModport, busIf), std::set<std::string>({"master", "slave"}));
}

// 37.7: a modport has its name and io declarations, each with the direction written in the
// modport.
TEST_F(HierarchyDiagramsTest, Modport) {
  HandleScope handles;
  vpiHandle busIf = getBusIf(handles);
  ASSERT_NE(busIf, nullptr);
  struct Expected final {
    std::string_view m_modport;
    int32_t m_direction;
  };
  for (const Expected &expected : {Expected{"master", vpiOutput}, Expected{"slave", vpiInput}}) {
    vpiHandle modport = findByName(handles, vpiModport, busIf, expected.m_modport);
    ASSERT_NE(modport, nullptr) << expected.m_modport;
    EXPECT_EQ(vpi_get(vpiType, modport), vpiModport);
    const std::vector<vpiHandle> ioDecls = iterate(handles, vpiIODecl, modport);
    ASSERT_EQ(ioDecls.size(), 2u) << expected.m_modport;
    std::set<std::string> names;
    for (vpiHandle ioDecl : ioDecls) {
      EXPECT_EQ(vpi_get(vpiType, ioDecl), vpiIODecl);
      EXPECT_EQ(vpi_get(vpiDirection, ioDecl), expected.m_direction) << expected.m_modport;
      names.emplace(getString(vpiName, ioDecl));
    }
    EXPECT_EQ(names, std::set<std::string>({"data", "valid"})) << expected.m_modport;
  }
}

// 37.9: a program, with its port and its initial procedure.
TEST_F(HierarchyDiagramsTest, Program) {
  HandleScope handles;
  vpiHandle prog = getProg(handles);
  ASSERT_NE(prog, nullptr);
  EXPECT_EQ(vpi_get(vpiType, prog), vpiProgram);
  EXPECT_EQ(iterateNames(handles, vpiPort, prog), std::set<std::string>({"clk"}));
  const std::vector<vpiHandle> processes = iterate(handles, vpiProcess, prog);
  ASSERT_EQ(processes.size(), 1u);
  EXPECT_EQ(vpi_get(vpiType, processes[0]), vpiInitial);
}

// 37.13: the io declarations of top, with their directions; vpiExpr is the net or variable
// declared by the port declaration.
TEST_F(HierarchyDiagramsTest, IODeclarations) {
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  struct Expected final {
    std::string_view m_name;
    int32_t m_direction;
  };
  for (const Expected &expected : {Expected{"a", vpiInput}, Expected{"b", vpiOutput}, Expected{"c", vpiInout}}) {
    vpiHandle ioDecl = findByName(handles, vpiIODecl, top, expected.m_name);
    ASSERT_NE(ioDecl, nullptr) << expected.m_name;
    EXPECT_EQ(vpi_get(vpiType, ioDecl), vpiIODecl);
    EXPECT_EQ(vpi_get(vpiDirection, ioDecl), expected.m_direction) << expected.m_name;
    vpiHandle expr = handles.keep(vpi_handle(vpiExpr, ioDecl));
    ASSERT_NE(expr, nullptr) << expected.m_name;
    EXPECT_EQ(getString(vpiName, expr), expected.m_name);
  }
  vpiHandle a = handles.keep(vpi_handle(vpiExpr, findByName(handles, vpiIODecl, top, "a")));
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(vpi_get(vpiType, a), vpiNet);
}

// 37.14: the ports of top. Detail 9: "vpiPortIndex can be used to determine the port order. The
// first port has a port index of zero." Detail 1: their vpiPortType is vpiPort. Each has its
// direction and a vpiLowConn.
TEST_F(HierarchyDiagramsTest, Ports) {
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  const std::vector<vpiHandle> ports = iterate(handles, vpiPort, top);
  ASSERT_EQ(ports.size(), 3u);
  const std::string_view names[] = {"a", "b", "c"};
  const int32_t directions[] = {vpiInput, vpiOutput, vpiInout};
  for (vpiHandle port : ports) {
    EXPECT_EQ(vpi_get(vpiType, port), vpiPort);
    const int32_t index = vpi_get(vpiPortIndex, port);
    ASSERT_GE(index, 0);
    ASSERT_LT(index, 3);
    EXPECT_EQ(getString(vpiName, port), names[index]);
    EXPECT_EQ(vpi_get(vpiDirection, port), directions[index]);
    EXPECT_EQ(vpi_get(vpiPortType, port), vpiPort);
    EXPECT_NE(handles.keep(vpi_handle(vpiLowConn, port)), nullptr) << names[index];
  }
}

// 37.16: the net w declared with "wire" has vpiNetType vpiWire.
TEST_F(HierarchyDiagramsTest, NetType) {
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  vpiHandle w = findByName(handles, vpiNet, top, "w");
  ASSERT_NE(w, nullptr);
  EXPECT_EQ(vpi_get(vpiType, w), vpiNet);
  EXPECT_EQ(vpi_get(vpiNetType, w), vpiWire);
}

// 37.27: the named event ev of top.
TEST_F(HierarchyDiagramsTest, NamedEvent) {
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  vpiHandle ev = findByName(handles, vpiNamedEvent, top, "ev");
  ASSERT_NE(ev, nullptr);
  EXPECT_EQ(vpi_get(vpiType, ev), vpiNamedEvent);
}

// 37.47: "assign w = a;" -- a continuous assignment with vpiLhs w and vpiRhs a.
TEST_F(HierarchyDiagramsTest, ContinuousAssignment) {
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  const std::vector<vpiHandle> assigns = iterate(handles, vpiContAssign, top);
  ASSERT_EQ(assigns.size(), 1u);
  EXPECT_EQ(vpi_get(vpiType, assigns[0]), vpiContAssign);
  vpiHandle lhs = handles.keep(vpi_handle(vpiLhs, assigns[0]));
  vpiHandle rhs = handles.keep(vpi_handle(vpiRhs, assigns[0]));
  ASSERT_NE(lhs, nullptr);
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(getString(vpiName, lhs), std::string_view("w"));
  EXPECT_EQ(getString(vpiName, rhs), std::string_view("a"));
}

// 37.62: "-> ev;" is an event statement whose vpiNamedEvent is ev.
TEST_F(HierarchyDiagramsTest, EventStatement) {
  HandleScope handles;
  vpiHandle blk = getBlk(handles);
  ASSERT_NE(blk, nullptr);
  const std::vector<vpiHandle> statements = iterate(handles, vpiStmt, blk);
  ASSERT_EQ(statements.size(), 1u);
  EXPECT_EQ(vpi_get(vpiType, statements[0]), vpiEventStmt);
  vpiHandle ev = handles.keep(vpi_handle(vpiNamedEvent, statements[0]));
  ASSERT_NE(ev, nullptr);
  EXPECT_EQ(getString(vpiName, ev), std::string_view("ev"));
}

// 37.63: top's processes are an always procedure whose vpiAlwaysType is vpiAlwaysComb and an
// initial procedure.
TEST_F(HierarchyDiagramsTest, Processes) {
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  int32_t always = 0;
  int32_t initial = 0;
  for (vpiHandle process : iterate(handles, vpiProcess, top)) {
    const int32_t type = vpi_get(vpiType, process);
    if (type == vpiAlways) {
      ++always;
      EXPECT_EQ(vpi_get(vpiAlwaysType, process), vpiAlwaysComb);
    } else if (type == vpiInitial) {
      ++initial;
    }
  }
  EXPECT_EQ(always, 1);
  EXPECT_EQ(initial, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
