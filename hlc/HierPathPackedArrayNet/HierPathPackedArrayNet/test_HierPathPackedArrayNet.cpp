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

// Tests for tests/HierPathPackedArrayNet/dut.sv:
//
//   package rvfi_pkg;
//   localparam NRET = 1;
//   typedef struct packed { logic [NRET-1:0] trap; } rvfi_instr_t;
//   endpackage
//
//   module rvfi_tracer #(parameter int unsigned NR_COMMIT_PORTS = 2)(
//     input rvfi_pkg::rvfi_instr_t[NR_COMMIT_PORTS-1:0] rvfi_i
//   );
//   always_ff @(posedge clk_i) begin
//     for (int i = 0; i < NR_COMMIT_PORTS; i++) begin
//       if (rvfi_i[i].trap) begin
//       end
//     end
//   end
//   endmodule
//
// "rvfi_i[i].trap" first bit-selects an element of the packed-array port
// "rvfi_i" and then descends via a hierarchical path into the ".trap" field
// of the packed struct element type -- the array-select is applied *before*
// entering the hierarchical path (contrast with HierPathPackedStruct /
// HierPathSelect, where the select applies to a field already reached via a
// hierarchical path).
//
// "rvfi_i" is declared with a data type only ("input rvfi_pkg::rvfi_instr_t
// ... rvfi_i") -- no "wire"/"var" keyword is written. Per IEEE 1800-2023
// Sec 23.2.2.3, an ANSI "input" port whose port kind is omitted defaults to
// a net of the default net type (wire) even when a data type is given;
// only an "output" port with an explicit data type defaults to a variable.
//
// Checked:
//   - module "rvfi_tracer" exists and its port "rvfi_i" is a wire Net (not
//     a Variable)
//   - the always_ff / begin / for / begin / if nesting is present
//   - the if-condition is a hierarchical RefObj with 2 path elements:
//     a BitSelect "rvfi_i[i]" (prefix RefObj "rvfi_i" bound to the Net,
//     index "i"), then RefObj "trap"
//   - the undeclared clk_i in "@(posedge clk_i)" is reported where it is
//     used (ReportsUndefinedVariables)

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/for_stmt.h>
#include <hldb/if_stmt.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class HierPathPackedArrayNetTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "HierPathPackedArrayNet.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTracer() {
    return hldb::findByDefName<hldb::Module>("rvfi_tracer", m_design->getAllModules());
  }

  // Descends always_ff -> event-control -> begin -> for -> begin -> if,
  // returning the IfStmt's condition, or nullptr if any expected link is
  // missing.  The "begin" after "@(posedge clk_i)" is the user's own block
  // and holds the for loop.  (The original helper skipped that begin.)
  static const hldb::Expr *findIfCondition(const hldb::Module *mod) {
    if (mod == nullptr || mod->getProcesses() == nullptr) return nullptr;
    for (const hldb::Any *const proc : *mod->getProcesses()) {
      const hldb::Always *const always = any_cast<hldb::Always>(proc);
      if (always == nullptr) continue;
      const hldb::EventControl *const evc = always->getStmt<hldb::EventControl>();
      if (evc == nullptr) continue;
      // const hldb::ForStmt *const forStmt = evc->getStmt<hldb::ForStmt>();
      const hldb::Begin *const outer = evc->getStmt<hldb::Begin>();
      if (outer == nullptr || outer->getStmts() == nullptr) continue;
      for (const hldb::Any *const o : *outer->getStmts()) {
        const hldb::ForStmt *const forStmt = any_cast<hldb::ForStmt>(o);
        if (forStmt == nullptr) continue;
        const hldb::Begin *const body = forStmt->getStmt<hldb::Begin>();
        if (body == nullptr || body->getStmts() == nullptr) continue;
        for (const hldb::Any *const s : *body->getStmts()) {
          const hldb::IfStmt *const ifStmt = any_cast<hldb::IfStmt>(s);
          if (ifStmt != nullptr) return ifStmt->getCondition();
        }
      }
    }
    return nullptr;
  }
};

TEST_F(HierPathPackedArrayNetTest, ModuleExists) { EXPECT_NE(getTracer(), nullptr); }

TEST_F(HierPathPackedArrayNetTest, RvfiIIsNetNotVariable) {
  // Per IEEE 1800-2023 Sec 23.2.2.3: an ANSI "input" port with a data type
  // but no port kind defaults to a net of the default net type (wire); the
  // Sec 6.7/6.8 "no net-type keyword means variable" rule does not apply to
  // input ports.
  const hldb::Module *const mod = getTracer();
  ASSERT_NE(mod, nullptr);
  // const hldb::Variable *const asVar = hldb::findByName<hldb::Variable>("rvfi_i", mod->getVariables());
  // EXPECT_NE(asVar, nullptr) << "'rvfi_i' has no net-type keyword and must be modeled as a Variable";
  // const hldb::Net *const asNet = hldb::findByName<hldb::Net>("rvfi_i", mod->getNets());
  // EXPECT_EQ(asNet, nullptr) << "'rvfi_i' must not be modeled as a Net (no net-type keyword given)";
  const hldb::Net *const asNet = hldb::findByName<hldb::Net>("rvfi_i", mod->getNets());
  ASSERT_NE(asNet, nullptr) << "'rvfi_i' is an input port and must be modeled as a Net";
  EXPECT_EQ(asNet->getNetType(), vpiWire);
  EXPECT_EQ(hldb::findByName<hldb::Variable>("rvfi_i", mod->getVariables()), nullptr)
      << "'rvfi_i' is an input port -- it must not also appear in vpiVariables";
}

TEST_F(HierPathPackedArrayNetTest, IfConditionExists) { EXPECT_NE(findIfCondition(getTracer()), nullptr); }

TEST_F(HierPathPackedArrayNetTest, ConditionIsArraySelectThenHierPathToTrap) {
  const hldb::Expr *const cond = findIfCondition(getTracer());
  ASSERT_NE(cond, nullptr);
  const hldb::RefObj *const hierPath = any_cast<hldb::RefObj>(cond);
  ASSERT_NE(hierPath, nullptr) << "'rvfi_i[i].trap' condition should be a hierarchical RefObj";

  ASSERT_NE(hierPath->getPathElems(), nullptr);
  ASSERT_EQ(hierPath->getPathElems()->size(), 2u);

  const hldb::Expr *const first = any_cast<hldb::Expr>(hierPath->getPathElems()->at(0));
  ASSERT_NE(first, nullptr);
  // A select is named after what it selects from (IEEE 1800-2023 Sec 37.42); its text as
  // written is its decompile.
  EXPECT_EQ(first->getName(), std::string_view("rvfi_i"));
  EXPECT_EQ(first->getDecompile(), std::string_view{"rvfi_i[i]"});
  const hldb::BitSelect *const arraySel = any_cast<hldb::BitSelect>(first);
  ASSERT_NE(arraySel, nullptr) << "first path element 'rvfi_i[i]' should be a BitSelect";
  ASSERT_NE(arraySel->getPrefix(), nullptr);
  const hldb::RefObj *const base = arraySel->getPrefix<hldb::RefObj>();
  ASSERT_NE(base, nullptr) << "BitSelect prefix should be a RefObj";
  EXPECT_EQ(base->getName(), std::string_view{"rvfi_i"});
  ASSERT_NE(base->getActual(), nullptr);
  EXPECT_EQ(base->getActual()->getAnyType(), hldb::AnyType::Net);
  ASSERT_NE(arraySel->getIndex(), nullptr);
  const hldb::RefObj *const idx = arraySel->getIndex<hldb::RefObj>();
  ASSERT_NE(idx, nullptr);
  EXPECT_EQ(idx->getName(), std::string_view{"i"});

  const hldb::Any *const second = hierPath->getPathElems()->at(1);
  ASSERT_NE(second, nullptr);
  EXPECT_EQ(second->getName(), std::string_view{"trap"});
}

// IEEE 1800-2023 Sec 6.10 declares an implicit net only for an undeclared name that is the target of a
// continuous assignment or appears in a port connection. Any other use of a name declared nowhere in
// scope is an error, here reported as CompUndefinedVariable at each use.
TEST_F(HierPathPackedArrayNetTest, ReportsUndefinedVariables) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "clk_i", 16, 21), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
