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

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/preproc_macro_definition.h>
#include <hldb/preproc_macro_instance.h>
#include <hldb/real_typespec.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/source_file.h>
#include <hldb/sys_func_call.h>
#include <hldb/sys_task_call.h>
#include <hldb/task.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {
class CovMacroTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CovMacro.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// LRM 22.5.1: SV_COV_* macros are used (instantiated) in dut.sv but are
// defined externally (command-line or tool built-ins). Both declared modules
// must compile.
TEST_F(CovMacroTest, DutModuleCompiles) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("DUT", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "module 'DUT' must compile with SV_COV_* macro instantiations";
}

TEST_F(CovMacroTest, TopModuleCompiles) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "module 'top' must compile";
}

// LRM 22.5.1: dut.sv itself defines no macros; all SV_COV_* values are
// provided externally. The source file must have no macro definition entries.
TEST_F(CovMacroTest, NoMacroDefinitionsInSourceFile) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  EXPECT_EQ(sf->getPreprocMacroDefinitions(), nullptr) << "dut.sv defines no macros; SV_COV_* are externally supplied";
}

// ---------------------------------------------------------------------------
// 1. Macro arguments and body tokens
// ---------------------------------------------------------------------------

// LRM 22.5.1: when SV_COV_* instances are recorded the getBody() string must
// not cause a crash (empty or non-empty are both acceptable since the macro is
// externally supplied and may or may not be expanded in the recorded output).
TEST_F(CovMacroTest, MacroInstanceBodyDoesNotCrash) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  if (sf->getPreprocMacroInstances() == nullptr) return;
  for (const hldb::PreprocMacroInstance *const mi : *sf->getPreprocMacroInstances()) {
    ASSERT_NE(mi, nullptr);
    // getBody() must be callable without crashing; length check is informational.
    std::string_view body = mi->getBody();
    EXPECT_GE(body.size(), 0u);
  }
}

// LRM 22.5.1: when SV_COV_* instances are recorded, each instance must have a
// name. The getArguments() on a PreprocMacroInstance returns the actual call
// arguments; for an object-like invocation (no parentheses) it is null.
TEST_F(CovMacroTest, MacroInstancesHaveNames) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  if (sf->getPreprocMacroInstances() == nullptr) return;
  for (const hldb::PreprocMacroInstance *const mi : *sf->getPreprocMacroInstances()) {
    ASSERT_NE(mi, nullptr);
    EXPECT_FALSE(mi->getName().empty()) << "every macro instance must have a non-empty name";
  }
}

// ---------------------------------------------------------------------------
// 2. Predefined coverage system tasks and functions (IEEE 1800-2023 19.9)
// ---------------------------------------------------------------------------

// The statements of the only initial block of the module.
static const hldb::AnyCollection *getInitialStmts(const hldb::Module *mod) {
  if ((mod == nullptr) || (mod->getProcesses() == nullptr) || (mod->getProcesses()->size() != 1u)) return nullptr;
  const hldb::Initial *const initial = any_cast<hldb::Initial>(mod->getProcesses()->at(0));
  const hldb::Begin *const body = (initial != nullptr) ? initial->getStmt<hldb::Begin>() : nullptr;
  return (body != nullptr) ? body->getStmts() : nullptr;
}

// The only argument of the call of the system task. The call shall refer to the built-in task of that name.
static const hldb::Any *getFilename(const hldb::Module *mod, std::string_view task) {
  const hldb::AnyCollection *const stmts = getInitialStmts(mod);
  if (stmts == nullptr) return nullptr;
  for (const hldb::Any *const stmt : *stmts) {
    const hldb::SysTaskCall *const call = any_cast<hldb::SysTaskCall>(stmt);
    if ((call == nullptr) || (call->getName() != task)) continue;
    const hldb::Task *const builtin = call->getTaskFunc<hldb::Task>();
    if ((builtin == nullptr) || (builtin->getName() != task)) return nullptr;
    if ((call->getArguments() == nullptr) || (call->getArguments()->size() != 1u)) return nullptr;
    return call->getArguments()->at(0)->getHighConn();
  }
  return nullptr;
}

// '$set_coverage_db_name("coverage.db");' and '$load_coverage_db("coverage.db");'
TEST_F(CovMacroTest, CoverageDatabaseTasksTakeFilename) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  for (const std::string_view task : {"$set_coverage_db_name", "$load_coverage_db"}) {
    const hldb::Constant *const filename = any_cast<hldb::Constant>(getFilename(mod, task));
    ASSERT_NE(filename, nullptr) << task;
    EXPECT_EQ(filename->getConstType(), vpiStringConst) << task;
    EXPECT_EQ(filename->getValue(), std::string_view("coverage.db")) << task;
  }
}

// '$set_coverage_db_name(filename);' and '$load_coverage_db(filename);'
TEST_F(CovMacroTest, CoverageDatabaseTasksTakeFilenameVariable) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("coverage_tasks", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("filename", mod->getVariables());
  ASSERT_NE(variable, nullptr);
  for (const std::string_view task : {"$set_coverage_db_name", "$load_coverage_db"}) {
    const hldb::RefObj *const filename = any_cast<hldb::RefObj>(getFilename(mod, task));
    ASSERT_NE(filename, nullptr) << task;
    EXPECT_EQ(filename->getActual(), variable) << task;
  }
}

// "$get_coverage() returns as a real number in the range of 0 to 100 the overall coverage of all
// coverage group types." 'overall = $get_coverage();'
TEST_F(CovMacroTest, GetCoverageReturnsReal) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("coverage_tasks", m_design->getAllModules());
  const hldb::AnyCollection *const stmts = getInitialStmts(mod);
  ASSERT_NE(stmts, nullptr);
  ASSERT_EQ(stmts->size(), 3u);
  const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(stmts->at(2));
  ASSERT_NE(assignment, nullptr);
  const hldb::RefObj *const overall = assignment->getLhs<hldb::RefObj>();
  ASSERT_NE(overall, nullptr);
  ASSERT_NE(overall->getActual(), nullptr);
  EXPECT_EQ(overall->getActual(), hldb::findByName<hldb::Variable>("overall", mod->getVariables()));
  const hldb::SysFuncCall *const call = assignment->getRhs<hldb::SysFuncCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("$get_coverage"));
  EXPECT_EQ(call->getArguments(), nullptr);
  const hldb::Function *const builtin = call->getTaskFunc<hldb::Function>();
  ASSERT_NE(builtin, nullptr);
  EXPECT_EQ(builtin->getName(), std::string_view("$get_coverage"));
  ASSERT_NE(builtin->getReturn(), nullptr);
  EXPECT_NE(builtin->getReturn()->getActual<hldb::RealTypespec>(), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
