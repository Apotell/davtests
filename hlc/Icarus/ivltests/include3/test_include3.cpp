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

// An include written relative to the parent of the working directory (IEEE 1800-2023 Sec 22.4):
//
//   `include "ivltests/include2.v"  // line 22 of include3.v
//   `include "ivltests/include1.v"  // in include2.v
//   `include "ivltests/else3.v"  // in include1.v
//
// else3.v holds:
//   module ifdef1; reg error;
//     `ifdef DOUBLE initial ... `else `ifdef NOCODE initial ... `else initial ... `endif `endif
//     initial begin ... end
//   endmodule
//
// The source was written for a run from tests/Icarus; the test is compiled with -wd tests/Icarus and
// +incdir+., so "ivltests/..." is found through the include directory ".". The included text replaces the
// directive (Sec 22.4), so the design holds module ifdef1. Neither DOUBLE nor NOCODE is defined, so only the
// last `else branch is compiled (Sec 22.6): ifdef1 has two initial procedures.
//
// Source: tests/Icarus/ivltests/include3.v

#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/process_stmt.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class Include3Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "include3.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Include3Test, IncludedModuleIsCompiled) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("ifdef1", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "module 'ifdef1' (from else3.v) not found";
  const hldb::Variable *const error = hldb::findByName<hldb::Variable>("error", module->getVariables());
  ASSERT_NE(error, nullptr) << "reg 'error' not found";
  EXPECT_EQ(hldb::getBitWidth(error).value_or(0), 1u);
}

TEST_F(Include3Test, OnlyTheActiveBranchIsCompiled) {
  // The `else branch of `ifdef NOCODE, plus the initial after the conditional.
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("ifdef1", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  ASSERT_NE(module->getProcesses(), nullptr);
  EXPECT_EQ(module->getProcesses()->size(), 2u);
  for (const hldb::Process *const process : *module->getProcesses()) {
    EXPECT_EQ(process->getAnyType(), hldb::AnyType::Initial);
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
