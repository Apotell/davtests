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

// Validates the `line compiler directive.
//
// IEEE 1800-2023 Sec 22.12: "The `line directive shall set the line number
// and file name of the following line to those specified in the directive."
//
// SV source:
//   16: module directives();
//   17:   `line 1 "5.6.4--compiler-directives-debug-line.sv" 1
//   18:   logic after_line;     -- reported as line 1
//   19: `line 100 "remapped.sv" 0
//   20:   logic after_remap;    -- reported as line 100 of remapped.sv
//   21: endmodule
//
// HLDB structure:
//   Module name:directives  -- variables after_line and after_remap, no nets,
//                              no processes

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/variable.h>

namespace hlc {

class CompilerDirectivesDebugLine : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.4--compiler-directives-debug-line.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("directives", d->getAllModules());
}

// ----
// The `line directive is consumed without error; the module compiles cleanly.
// ----
TEST_F(CompilerDirectivesDebugLine, ModuleExists) {
  ASSERT_NE(getTop(m_design), nullptr) << "module 'directives' not found";
}

TEST_F(CompilerDirectivesDebugLine, NoNets) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getNets() || m->getNets()->empty()) << "`line directive should produce no net declarations";
}

TEST_F(CompilerDirectivesDebugLine, NoProcesses) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getProcesses() || m->getProcesses()->empty()) << "`line directive should produce no processes";
}

// ----
// Sec 22.12: the line after `line 1 ... is line 1.
// ----
TEST_F(CompilerDirectivesDebugLine, LineNumberIsRemapped) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("after_line", m->getVariables());
  ASSERT_NE(v, nullptr) << "variable 'after_line' not found";
  EXPECT_EQ(v->getStartLine(), 1u) << "the line after `line 1 is line 1";
}

// ----
// Sec 22.12: the line after `line 100 "remapped.sv" 0 is line 100 of
// remapped.sv.
// ----
TEST_F(CompilerDirectivesDebugLine, LineNumberAndFileAreRemapped) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("after_remap", m->getVariables());
  ASSERT_NE(v, nullptr) << "variable 'after_remap' not found";
  EXPECT_EQ(v->getStartLine(), 100u) << "the line after `line 100 is line 100";
  const std::string_view file = v->getFile();
  const std::string_view name("remapped.sv");
  EXPECT_TRUE((file.size() >= name.size()) && (file.substr(file.size() - name.size()) == name))
      << "the line after `line 100 \"remapped.sv\" is in remapped.sv, got " << file;
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
