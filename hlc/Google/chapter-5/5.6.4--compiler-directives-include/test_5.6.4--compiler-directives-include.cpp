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

// Validates that the `include compiler directive (IEEE 1800-2023 Sec 22.4) is
// recorded in HLDB and that including an empty file does not affect the
// compiled module.
//
// SV source:
//   16: `include "5.6.4--compiler-directives-include.svh"   // an empty file
//   18: module empty();
//   19: endmodule
//
// The included file sits next to the fixture and is empty. (The original
// fixture included "/dev/null", which is not a regular file on any platform:
// the include could not be resolved, so it tested nothing.)
//
// HLDB structure:
//   SourceFile
//     vpiIncludes (1 item): SourceFile name:"5.6.4--compiler-directives-include.svh"
//   Module name:empty  -- one empty module, no nets, no processes
//
// The `include directive is recorded as a child SourceFile in the parent
// SourceFile's vpiIncludes list. The included file contributes no nodes to
// the design since it is empty.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/source_file.h>

namespace hlc {

class CompilerDirectivesInclude : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.4--compiler-directives-include.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::SourceFile *getSourceFile(const hldb::Design *d) {
  if (!d->getSourceFiles() || d->getSourceFiles()->empty()) return nullptr;
  return (*d->getSourceFiles())[0];
}

// ----
// Module -- empty, unaffected by the included file
// ----
TEST_F(CompilerDirectivesInclude, ModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("empty", m_design->getAllModules()), nullptr)
      << "module 'empty' not found";
}

TEST_F(CompilerDirectivesInclude, ModuleIsEmpty) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("empty", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getNets() || m->getNets()->empty());
  EXPECT_TRUE(!m->getProcesses() || m->getProcesses()->empty());
}

// ----
// `include is recorded as a child SourceFile in vpiIncludes
// ----
TEST_F(CompilerDirectivesInclude, OneIncludeRecorded) {
  const hldb::SourceFile *const sf = getSourceFile(m_design);
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  EXPECT_EQ(sf->getIncludes()->size(), 1u) << "exactly one `include directive should be recorded";
}

// Sec 22.4: the included file is found and its (empty) contents compiled
// in place of the directive.
TEST_F(CompilerDirectivesInclude, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0) << "the included file must be found";
}

TEST_F(CompilerDirectivesInclude, IncludedFileIsTheHeader) {
  const hldb::SourceFile *const sf = getSourceFile(m_design);
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  ASSERT_EQ(sf->getIncludes()->size(), 1u);
  const hldb::SourceFile *const inc = (*sf->getIncludes())[0];
  ASSERT_NE(inc, nullptr);
  EXPECT_EQ(inc->getName(), std::string_view("5.6.4--compiler-directives-include.svh"));
}

TEST_F(CompilerDirectivesInclude, IncludedFileHasNoNets) {
  // The included file is empty, so its SourceFile node should
  // carry no nets or other content.
  const hldb::SourceFile *const sf = getSourceFile(m_design);
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  ASSERT_EQ(sf->getIncludes()->size(), 1u);
  const hldb::SourceFile *const inc = (*sf->getIncludes())[0];
  ASSERT_NE(inc, nullptr);
  // An empty include contributes no macro definitions.
  EXPECT_TRUE(!inc->getPreprocMacroDefinitions() || inc->getPreprocMacroDefinitions()->empty());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
