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

// A macro defined before an include is visible in the included text (IEEE 1800-2023 Sec 22.4, Sec 22.5.1):
//
//   `define LINE_A
//   `include "ivltests/pr224.v"  // line 2
//
// pr224.v holds:
//   module test; reg clk; reg [3:0] ack;
//     task first; input [1:0] p;
//       begin
//         @(posedge clk); $display(...);
//   `ifdef LINE_A
//         @(posedge ack[p]); $display(...);
//   `else
//         @(posedge ack); $display(...);
//   `endif
//         @(posedge clk); $display(...); $display("PASSED"); $finish;
//       end
//     endtask
//     ...
//   endmodule
//
// The source was written for a run from tests/Icarus; the test is compiled with -wd tests/Icarus and
// +incdir+., so "ivltests/pr224.v" is found through the include directory ".". LINE_A is defined, so the
// `ifdef branch is compiled and the `else branch is not (Sec 22.6): the task waits on posedge ack[p].
//
// Source: tests/Icarus/ivltests/pr224a.v

#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/task.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class Pr224aTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pr224a.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Task *getFirst() {
    const hldb::Module *const module = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
    if (module == nullptr) return nullptr;
    return hldb::findByName<hldb::Task>("first", module->getTaskFuncs());
  }
};

TEST_F(Pr224aTest, IncludedModuleIsCompiled) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "module 'test' (from pr224.v) not found";
  const hldb::Task *const first = getFirst();
  ASSERT_NE(first, nullptr) << "task 'first' not found";
  ASSERT_NE(first->getIODecls(), nullptr);
  ASSERT_EQ(first->getIODecls()->size(), 1u);
  EXPECT_EQ(first->getIODecls()->at(0)->getName(), std::string_view("p"));
  EXPECT_EQ(first->getIODecls()->at(0)->getDirection(), vpiInput);
}

TEST_F(Pr224aTest, OnlyTheLineABranchIsCompiled) {
  // Three event controls in the task body: posedge clk, posedge ack[p] (the `ifdef LINE_A branch), posedge clk.
  const hldb::Task *const first = getFirst();
  ASSERT_NE(first, nullptr);
  const hldb::Begin *const body = first->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr) << "the body of 'first' is not a begin-end block";
  ASSERT_NE(body->getStmts(), nullptr);
  int32_t eventControls = 0;
  const hldb::BitSelect *ackSelect = nullptr;
  for (const hldb::Any *const stmt : *body->getStmts()) {
    const hldb::EventControl *const control = any_cast<hldb::EventControl>(stmt);
    if (control == nullptr) continue;
    ++eventControls;
    const hldb::Operation *const edge = any_cast<hldb::Operation>(control->getCondition());
    if ((edge == nullptr) || (edge->getOpType() != vpiPosedgeOp) || (edge->getOperands() == nullptr) ||
        edge->getOperands()->empty()) {
      continue;
    }
    if (const hldb::BitSelect *const select = any_cast<hldb::BitSelect>(edge->getOperands()->at(0))) {
      ackSelect = select;
    }
  }
  EXPECT_EQ(eventControls, 3);
  ASSERT_NE(ackSelect, nullptr) << "no @(posedge ack[p])";
  const hldb::RefObj *const prefix = ackSelect->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getName(), std::string_view("ack"));
  const hldb::RefObj *const index = any_cast<hldb::RefObj>(ackSelect->getIndex());
  ASSERT_NE(index, nullptr);
  EXPECT_EQ(index->getName(), std::string_view("p"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
