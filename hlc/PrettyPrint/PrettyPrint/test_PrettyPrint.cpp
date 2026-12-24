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
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Printer.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>

namespace hlc {
class PrettyPrint : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PrettyPrint.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PrettyPrint, MinusOp) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("dut", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "Module is null";

  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>("a", module->getParameters());
  ASSERT_NE(parameter, nullptr) << "Module/Parameter is null";

  const hldb::LogicTypespec *const typespec = hldb::getResolvedTypespec<hldb::LogicTypespec>(parameter);
  ASSERT_NE(typespec, nullptr) << "Module/Parameter/Typespec is null";

  const hldb::RangeCollection *const ranges = typespec->getRanges();
  ASSERT_NE(ranges, nullptr) << "Module/Parameter/Typespec/Ranges is null";
  ASSERT_FALSE(ranges->empty()) << "Module/Parameter/Typespec/Ranges is empty";

  const hldb::Range *const range = ranges->front();
  ASSERT_NE(range, nullptr) << "Module/Parameter/Typespec/Ranges::front is null";

  const hldb::Expr *const expr = range->getLeftExpr();
  ASSERT_NE(expr, nullptr) << "Module/Parameter/Typespec/Range/Left is null";

  // IEEE 1800-2023 Sec 37.59, detail 2: operands and operators are separated by a single space.
  ASSERT_EQ(hldb::prettyPrint(expr), std::string_view("SIZE - 1"));
}

TEST_F(PrettyPrint, Select) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("dut", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "Module is null";

  const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>("b", module->getParameters());
  ASSERT_NE(p, nullptr) << "Module/Parameter is null";

  const hldb::Expr *const rhs = p->getExpr();
  ASSERT_NE(rhs, nullptr) << "Module/Parameter/Rhs is null";

  ASSERT_EQ(hldb::prettyPrint(rhs), "c[3][2][1:0]");
}

TEST_F(PrettyPrint, ConditionOp) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("dut", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "Module is null";

  const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>("d", module->getParameters());
  ASSERT_NE(p, nullptr) << "Module/Parameter is null";

  const hldb::Expr *const rhs = p->getExpr();
  ASSERT_NE(rhs, nullptr) << "Module/Parameter/Rhs is null";

  ASSERT_EQ(hldb::prettyPrint(rhs), "e ? 1 : 3");
}

TEST_F(PrettyPrint, SysFuncCall) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("dut", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "Module is null";

  const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>("f", module->getParameters());
  ASSERT_NE(p, nullptr) << "Module/Parameter is null";

  const hldb::Expr *const rhs = p->getExpr();
  ASSERT_NE(rhs, nullptr) << "Module/Parameter/Rhs is null";

  ASSERT_EQ(hldb::prettyPrint(rhs), "$sformatf(\"%d\", g)");
}

TEST_F(PrettyPrint, AssignmentPatternOp) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("dut", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "Module is null";

  const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>("h", module->getParameters());
  ASSERT_NE(p, nullptr) << "Module/Parameter is null";

  const hldb::Expr *const rhs = p->getExpr();
  ASSERT_NE(rhs, nullptr) << "Module/Parameter/Rhs is null";

  ASSERT_EQ(hldb::prettyPrint(rhs), "'{1, 2, 3}");
}

TEST_F(PrettyPrint, PackedArrayTypespec) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("dut", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "Module is null";

  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>("i", module->getParameters());
  ASSERT_NE(parameter, nullptr) << "Module/Parameter is null";

  const hldb::BitTypespec *const typespec = hldb::getResolvedTypespec<hldb::BitTypespec>(parameter);
  ASSERT_NE(typespec, nullptr) << "Module/Parameter/Typespec is null";

  ASSERT_EQ(hldb::prettyPrint(typespec), "bit [10:20][30:40]");
}

TEST_F(PrettyPrint, UnpackedArrayTypespec) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("dut", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "Module is null";

  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>("j", module->getParameters());
  ASSERT_NE(parameter, nullptr) << "Module/Parameter is null";

  const hldb::ArrayTypespec *const typespec = hldb::getResolvedTypespec<hldb::ArrayTypespec>(parameter);
  ASSERT_NE(typespec, nullptr) << "Module/Parameter/Typespec is null";

  ASSERT_EQ(hldb::prettyPrint(typespec), "int [10:20][30:40]");
}

TEST_F(PrettyPrint, UnpackedArrayTypespecOfPackedArrayTypespec_1) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("dut", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "Module is null";

  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>("k", module->getParameters());
  ASSERT_NE(parameter, nullptr) << "Module/Parameter is null";

  const hldb::ArrayTypespec *const typespec = hldb::getResolvedTypespec<hldb::ArrayTypespec>(parameter);
  ASSERT_NE(typespec, nullptr) << "Module/Parameter/Typespec is null";

  ASSERT_EQ(hldb::prettyPrint(typespec), "logic [10:20] [30:40]");
}

TEST_F(PrettyPrint, UnpackedArrayTypespecOfPackedArrayTypespec_2) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("dut", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "Module is null";

  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>("m", module->getParameters());
  ASSERT_NE(parameter, nullptr) << "Module/Parameter is null";

  const hldb::ArrayTypespec *const typespec = hldb::getResolvedTypespec<hldb::ArrayTypespec>(parameter);
  ASSERT_NE(typespec, nullptr) << "Module/Parameter/Typespec is null";

  ASSERT_EQ(hldb::prettyPrint(typespec), "l [10:20] [30:40]");
}

// IEEE 1800-2023 Sec 6.10 declares an implicit net only for an undeclared name that is the target of a
// continuous assignment or appears in a port connection. Any other use of a name declared nowhere in
// scope is an error, here reported as UndefinedVariable at each use.
TEST_F(PrettyPrint, ReportsUndefinedVariables) {
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "SIZE", 2, 21), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "c", 3, 18), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "e", 4, 18), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "g", 5, 34), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
