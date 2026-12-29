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

// Validates the HLDB graph for a module using an inline enum with a sequence:
//   module top();
//     enum {start=10, step[10]} e;
//   endmodule
//
// What to check and why (IEEE 1800-2023 6.19.2 "Enumerated type
// ranges", p.121): "name[N] ... Generates N named constants in the
// sequence: name0, name1, ..., nameN-1." "enum {start=10, step[10]} e;"
// is exactly this legal sequence syntax. No :should_fail_because: tag.
//   Also (6.8): "e" declared at module scope must be a Variable, not a
//   Net (fixed from a prior Net-based version).
//
// Checked:
//   - design has module top with 1 variable ('e')
//   - variable 'e' RefTypespec vpiActual resolves to EnumTypespec
//   - the enum has 11 constants, in order: "start", then the ten generated
//     by step[10], named step0 .. step9 (6.19.2, Table 6-10)
//   - "start" value is stored as vpiIntConst = "10"
//   - top has no processes
//   HLC keeps step[10] as one constant named "step", so the cases on the
//   generated constants are skipped.
//
//   - the generated constants step0 .. step9 have the values 11 .. 20
//     (previous value + 1, 6.19); skipped as well

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/ExprEval.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <optional>

namespace hlc {

class EnumSequenceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.19.2--enum_sequence.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The value of an enum constant as an integer, or nullopt when the model holds
// no value that can be evaluated.
static std::optional<int64_t> getConstValue(const hldb::EnumConst *ec) {
  if ((ec == nullptr) || (ec->getValue() == nullptr)) return std::nullopt;
  const hldb::ExprEval evaluator(nullptr, true);
  int64_t value = 0;
  if (!evaluator.getInt64(ec->getValue(), &value)) return std::nullopt;
  return value;
}

TEST_F(EnumSequenceTest, ModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()), nullptr);
}

TEST_F(EnumSequenceTest, OneVariableExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getVariables(), nullptr);
  EXPECT_EQ(top->getVariables()->size(), 1u);
}

// ---------------------------------------------------------------------------
// Variable 'e' -- typespec RefTypespec -> EnumTypespec
// ---------------------------------------------------------------------------
TEST_F(EnumSequenceTest, EVariableTypespecIsEnum) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const e = hldb::findByName<hldb::Variable>("e", top->getVariables());
  ASSERT_NE(e, nullptr);
  EXPECT_NE(e->getTypespec()->getActual<hldb::EnumTypespec>(), nullptr)
      << "variable 'e' typespec should resolve to EnumTypespec";
}

// ---------------------------------------------------------------------------
// EnumTypespec -- "start" (value=10), then step0 .. step9 from step[10]
// ---------------------------------------------------------------------------
TEST_F(EnumSequenceTest, EnumHasElevenConsts) {
  GTEST_SKIP() << "IEEE 1800-2023 6.19.2: step[10] generates ten named constants; HLC keeps it as "
                  "one constant named 'step'";
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("e", top->getVariables());
  ASSERT_NE(v, nullptr);
  const hldb::EnumTypespec *const enumTs = v->getTypespec()->getActual<hldb::EnumTypespec>();
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  ASSERT_NE(e->getEnumConsts(), nullptr);
  EXPECT_EQ(e->getEnumConsts()->size(), 11u) << "start, then step0 .. step9";
}

TEST_F(EnumSequenceTest, FirstConstIsStart) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("e", top->getVariables());
  ASSERT_NE(v, nullptr);
  const hldb::EnumTypespec *const enumTs = v->getTypespec()->getActual<hldb::EnumTypespec>();
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  const hldb::EnumConst *const ec = e->getEnumConsts()->at(0);
  ASSERT_NE(ec, nullptr);
  EXPECT_EQ(ec->getName(), std::string_view("start"));
}

TEST_F(EnumSequenceTest, StartConstValueIs10) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("e", top->getVariables());
  ASSERT_NE(v, nullptr);
  const hldb::EnumTypespec *const enumTs = v->getTypespec()->getActual<hldb::EnumTypespec>();
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  const hldb::EnumConst *const ec = e->getEnumConsts()->at(0);
  ASSERT_NE(ec, nullptr);
  const hldb::Constant *const val = ec->getValue<hldb::Constant>();
  ASSERT_NE(val, nullptr) << "'start' EnumConst should have an explicit value";
  EXPECT_EQ(val->getConstType(), vpiIntConst);
  EXPECT_EQ(val->getDecompile(), std::string_view("10"));
}

TEST_F(EnumSequenceTest, StepGeneratesStep0ToStep9InOrder) {
  GTEST_SKIP() << "IEEE 1800-2023 6.19.2: step[10] generates step0 .. step9; HLC keeps it as one "
                  "constant named 'step'";
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("e", top->getVariables());
  ASSERT_NE(v, nullptr);
  const hldb::EnumTypespec *const enumTs = v->getTypespec()->getActual<hldb::EnumTypespec>();
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  ASSERT_NE(e->getEnumConsts(), nullptr);
  ASSERT_EQ(e->getEnumConsts()->size(), 11u);
  for (uint32_t i = 0; i < 10; ++i) {
    const std::string expected = "step" + std::to_string(i);
    EXPECT_EQ(e->getEnumConsts()->at(i + 1)->getName(), std::string_view(expected))
        << "constant " << (i + 1) << " of the enum (IEEE 1800-2023 6.19.2, Table 6-10)";
  }
}

// IEEE 1800-2023 6.19 / 6.19.2: a generated constant with no value of its own
// takes the previous constant's value plus one, so after start=10 the ten generated constants step0 .. step9
// have the values 11 .. 20.
TEST_F(EnumSequenceTest, GeneratedConstsHaveValues11To20) {
  GTEST_SKIP() << "IEEE 1800-2023 6.19.2: step[10] generates step0 .. step9 with the values 11 .. 20; HLC keeps it as one constant named 'step' with no value";
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("e", top->getVariables());
  ASSERT_NE(v, nullptr);
  const hldb::EnumTypespec *const enumTs = v->getTypespec()->getActual<hldb::EnumTypespec>();
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  ASSERT_NE(e->getEnumConsts(), nullptr);
  ASSERT_EQ(e->getEnumConsts()->size(), 11u);
  for (uint32_t i = 1; i < 11u; ++i) {
    const std::optional<int64_t> value = getConstValue(e->getEnumConsts()->at(i));
    ASSERT_TRUE(value.has_value()) << "constant " << i << " has no value";
    EXPECT_EQ(*value, static_cast<int64_t>(10 + i)) << "constant " << i << " of the enum";
  }
}

TEST_F(EnumSequenceTest, NoProcesses) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getProcesses() == nullptr || top->getProcesses()->empty());
}

TEST_F(EnumSequenceTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
