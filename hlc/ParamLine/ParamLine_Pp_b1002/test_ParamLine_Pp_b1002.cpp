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

// Validates the HLDB model built for tests/ParamLine/dut.sv compiled with the
// command-line option -Pp='b1002 (ParamLine_Pp_b1002.hlc), which overrides the
// parameter p of the top-level module top:
//
//   module top();
//       parameter p = 1'b0;
//      if (p == "BLAH") begin
//         GOOD_BLAH good();
//      end
//      if (p == 4'b1001) begin
//         GOOD_BIN1 good();
//      end
//      if (p == 4'b1011) begin
//         GOOD_BIN2 good();
//      end
//      if (p == 'hFF) begin
//         GOOD_HEXA good();
//      end
//      if (p == -12) begin
//         GOOD_MINUS12 good();
//      end
//      if (p == 12) begin
//         GOOD_12 good();
//      end
//      if (p == 12.12) begin
//         GOOD_REAL12 good();
//      end
//      if (p == 0) begin
//         GOOD_0 good();
//      end
//      if (p == "STR.WITH.DOT") begin
//         GOOD_STR_WITH_DOT good();
//      end
//      if (p == "-STR") begin
//         GOOD_MINUS_STR good();
//      end
//   endmodule
//
// The fixture is shared by ten variants, each of which sets p from the
// command line to a value that one of the ten 'if' constructs tests. The
// point is overriding a top-level parameter with values of different kinds
// (string, real, sized and unsized based, negative), and the regression this
// file exists to catch is HLC applying the value with the wrong type or size,
// so that the wrong conditional generate block (27.5) is selected, or none.
// p has no type or range, so 6.20.2 gives it "the type and range of the final
// value assigned to the parameter, after any value overrides have been
// applied". None of the GOOD_* modules is defined in the file.
//
// The command line is not part of IEEE 1800. This file assumes HLC reads the
// option value as the SystemVerilog literal it spells, with double quotes
// making a string literal (5.9).
//
// Value: 'b1002 is not a legal literal. 5.7.1: "The third token, an unsigned
// number, shall consist of digits that are legal for the specified base
// format", and 2 is not a binary digit. The value arrives on the command
// line, which IEEE 1800 does not define, so the standard decides neither how
// HLC must report it nor which block, if any, is selected. This file
// therefore checks only the parts of the model that do not depend on the
// value of p.
//
// What is checked, and why:
//   - '()' declares one null port (37.14 detail 10, "module M();")
//   - p is overridable (top has no parameter port list, 6.20.1), and the
//     definition keeps its default 1'b0
//   - top holds exactly 10 generate constructs, all 'if' (27.5), in source
//     order; each condition is vpiEqOp (11.4.5) over the RefObj p, bound to
//     top's Parameter, and the literal written
//   - the string, binary, hexadecimal and real literals have the constant
//     types vpiStringConst, vpiBinaryConst, vpiHexConst and vpiRealConst
//     (5.9, 5.7.1, 5.7.2); -12 is the unary minus of 12 (11.4.3)
//   - each block holds exactly one item, the instance 'good' of its GOOD_*
//     module
//   - when elaborated, top is the only top-level instance (23.3.1)
//
// Reduction and elaboration: only the top-level instance is checked after
// elaboration; the definition is asserted in every run.
//
// KNOWN COMPILER BUG (null port missing), not a defect in this test: HLC
// models an empty port list '()' with no port at all, although 37.14 detail
// 10 names "module M();" as declaring a null port. TopHasOneNullPort is
// expected to fail until HLC is fixed; it is intentionally not skipped or
// relaxed.
//
// What is NOT checked, and why:
//   - Any diagnostic, any value of p and any selected block. The standard
//     does not define the command line, so it does not say how an illegal
//     option value is treated.
//   - Source line numbers encode nothing about SystemVerilog semantics and
//     change whenever the fixture is reformatted, so none is asserted.

#include <hlc/Events/EventType.h>
#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/gen_scope.h>
#include <hldb/gen_scope_array.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/vpi_user.h>

#include <iterator>
#include <string>
#include <string_view>

namespace hlc {

// One 'if (p == <literal>)' construct of the fixture.
struct GoodBlock {
  std::string_view m_literal;
  int m_constType;
  std::string_view m_module;
};

// The ten constructs, in source order. m_constType is 0 where the literal's
// constant type is not asserted: -12 is an operation, and the VPI constant
// type of a plain decimal is left to the tool.
constexpr GoodBlock kBlocks[] = {
    {"\"BLAH\"", vpiStringConst, "GOOD_BLAH"},
    {"4'b1001", vpiBinaryConst, "GOOD_BIN1"},
    {"4'b1011", vpiBinaryConst, "GOOD_BIN2"},
    {"'hFF", vpiHexConst, "GOOD_HEXA"},
    {"-12", 0, "GOOD_MINUS12"},
    {"12", 0, "GOOD_12"},
    {"12.12", vpiRealConst, "GOOD_REAL12"},
    {"0", 0, "GOOD_0"},
    {"\"STR.WITH.DOT\"", vpiStringConst, "GOOD_STR_WITH_DOT"},
    {"\"-STR\"", vpiStringConst, "GOOD_MINUS_STR"},
};

class ParamLinePpB1002Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ParamLine_Pp_b1002.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::Parameter *getP() {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    return hldb::findByName<hldb::Parameter>("p", top->getParameters());
  }

  // The 'index'-th generate construct of top, or nullptr unless top holds
  // exactly 10 generate constructs.
  static const hldb::GenIf *getGenIf(size_t index) {
    const hldb::Module *const top = getTop();
    if (top == nullptr || top->getGenStmts() == nullptr) return nullptr;
    if (top->getGenStmts()->size() != std::size(kBlocks)) return nullptr;
    return any_cast<hldb::GenIf>(top->getGenStmts()->at(index));
  }

  // The literal operand of construct 'index'.
  static const hldb::Any *getLiteral(size_t index) {
    const hldb::GenIf *const genIf = getGenIf(index);
    if (genIf == nullptr) return nullptr;
    const hldb::Operation *const eq = genIf->getCondition<hldb::Operation>();
    if (eq == nullptr || eq->getOperands() == nullptr || eq->getOperands()->size() != 2u) return nullptr;
    return eq->getOperands()->at(1);
  }

  // Verifies 'any' is the literal 'text': a Constant with that text, or, for
  // -12, the unary minus of the Constant 12 (11.4.3).
  static void ExpectLiteral(const hldb::Any *any, std::string_view text) {
    ASSERT_NE(any, nullptr) << "the literal " << text;
    if (const hldb::Constant *const c = any_cast<hldb::Constant>(any)) {
      EXPECT_EQ(c->getDecompile(), text);
      return;
    }
    const hldb::Operation *const minus = any_cast<hldb::Operation>(any);
    ASSERT_NE(minus, nullptr) << "the literal " << text << " is a Constant or a unary minus";
    ASSERT_EQ(text, "-12") << "only -12 is written with a sign";
    EXPECT_EQ(minus->getOpType(), vpiMinusOp) << "11.4.3: '-12' is the unary minus of 12";
    ASSERT_NE(minus->getOperands(), nullptr);
    ASSERT_EQ(minus->getOperands()->size(), 1u);
    const hldb::Constant *const twelve = any_cast<hldb::Constant>(minus->getOperands()->at(0));
    ASSERT_NE(twelve, nullptr);
    EXPECT_EQ(twelve->getDecompile(), "12");
  }
};

// Expected to fail until HLC is fixed -- see KNOWN COMPILER BUG (null port
// missing) in the file header.
TEST_F(ParamLinePpB1002Test, TopHasOneNullPort) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  ASSERT_NE(top->getPorts(), nullptr) << "37.14 detail 10: '()' declares a null port";
  ASSERT_EQ(top->getPorts()->size(), 1u) << "37.14 detail 10: '()' declares exactly one null port";
  EXPECT_EQ(top->getPorts()->at(0)->getName(), "") << "37.14 detail 8: a null port has no name";
  EXPECT_EQ(top->getPorts()->at(0)->getLowConn(), nullptr) << "37.14 detail 10: no low connection";
}

TEST_F(ParamLinePpB1002Test, PIsOverridableWithDefaultOneBitZero) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getParameters(), nullptr);
  EXPECT_EQ(top->getParameters()->size(), 1u);
  const hldb::Parameter *const p = getP();
  ASSERT_NE(p, nullptr) << "parameter 'p' not found";
  EXPECT_FALSE(p->getLocalParam()) << "6.20.1: top has no parameter port list, so 'p' is overridable";
  ASSERT_NE(top->getParameters(), nullptr);
  ASSERT_EQ(top->getParameters()->size(), 1u);
  const hldb::Constant *const def = any_cast<hldb::Parameter>(top->getParameters()->at(0))->getExpr<hldb::Constant>();
  ASSERT_NE(def, nullptr);
  EXPECT_EQ(def->getDecompile(), "1'b0") << "the definition keeps the default written in the source";
}

TEST_F(ParamLinePpB1002Test, TenGenerateIfsTestPInSourceOrder) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getGenStmts(), nullptr);
  ASSERT_EQ(top->getGenStmts()->size(), std::size(kBlocks)) << "27.5: the module writes 10 'if' constructs";
  for (size_t i = 0; i < std::size(kBlocks); ++i) {
    SCOPED_TRACE(testing::Message() << "construct " << (i + 1));
    const hldb::GenIf *const genIf = getGenIf(i);
    ASSERT_NE(genIf, nullptr) << "27.5: an 'if' generate construct";
    const hldb::Operation *const eq = genIf->getCondition<hldb::Operation>();
    ASSERT_NE(eq, nullptr);
    EXPECT_EQ(eq->getOpType(), vpiEqOp) << "11.4.5";
    ASSERT_NE(eq->getOperands(), nullptr);
    ASSERT_EQ(eq->getOperands()->size(), 2u);
    const hldb::RefObj *const p = any_cast<hldb::RefObj>(eq->getOperands()->at(0));
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(p->getName(), "p");
    ASSERT_NE(getP(), nullptr);
    EXPECT_EQ(p->getActual(), getP()) << "'p' is top's own parameter";
    ExpectLiteral(eq->getOperands()->at(1), kBlocks[i].m_literal);
  }
}

TEST_F(ParamLinePpB1002Test, LiteralsHaveTheirConstantTypes) {
  for (size_t i = 0; i < std::size(kBlocks); ++i) {
    if (kBlocks[i].m_constType == 0) continue;
    SCOPED_TRACE(testing::Message() << "construct " << (i + 1) << ", " << kBlocks[i].m_literal);
    const hldb::Constant *const c = any_cast<hldb::Constant>(getLiteral(i));
    ASSERT_NE(c, nullptr);
    EXPECT_EQ(c->getConstType(), kBlocks[i].m_constType) << "5.9, 5.7.1, 5.7.2";
  }
}

TEST_F(ParamLinePpB1002Test, EachBlockInstantiatesItsGoodModule) {
  for (size_t i = 0; i < std::size(kBlocks); ++i) {
    SCOPED_TRACE(testing::Message() << "construct " << (i + 1));
    const hldb::GenIf *const genIf = getGenIf(i);
    ASSERT_NE(genIf, nullptr);
    const hldb::GenBlock *const block = genIf->getStmt<hldb::GenBlock>();
    ASSERT_NE(block, nullptr) << "the 'if' writes a 'begin ... end' block";
    ASSERT_NE(block->getStmts(), nullptr);
    ASSERT_EQ(block->getStmts()->size(), 1u) << "the block holds one item";
    const hldb::RefInstance *const good = any_cast<hldb::RefInstance>(block->getStmts()->at(0));
    ASSERT_NE(good, nullptr) << "the item is a module instance";
    EXPECT_EQ(good->getName(), "good");
    ASSERT_NE(good->getTypespec(), nullptr);
    EXPECT_EQ(good->getTypespec()->getName(), kBlocks[i].m_module);
  }
}

TEST_F(ParamLinePpB1002Test, TopIsTheOnlyTopLevelInstance) {
  if (m_design->getElaborated()) {
    ASSERT_NE(m_design->getTopModules(), nullptr);
    ASSERT_EQ(m_design->getTopModules()->size(), 1u) << "23.3.1: top is the only module";
    EXPECT_EQ(m_design->getTopModules()->at(0)->getDefName(), "top");
  }
}

TEST_F(ParamLinePpB1002Test, UnelaboratedModelReportsEveryGenerateBranch) {
  // Which generate branch is taken is decided at elaboration (IEEE 1800-2023 27.5). A design that
  // is not elaborated holds every branch, so each one's names are looked up and reported. In an
  // elaborated design only the selected branch is instantiated, and these reports are not expected.
  if (!m_design->getElaborated()) {
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "GOOD_BLAH", 4, 7), nullptr)
        << "every generate branch is compiled when the design is not elaborated";
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "GOOD_BIN1", 7, 7), nullptr)
        << "every generate branch is compiled when the design is not elaborated";
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "GOOD_BIN2", 10, 7), nullptr)
        << "every generate branch is compiled when the design is not elaborated";
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "GOOD_HEXA", 13, 7), nullptr)
        << "every generate branch is compiled when the design is not elaborated";
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "GOOD_MINUS12", 16, 7), nullptr)
        << "every generate branch is compiled when the design is not elaborated";
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "GOOD_12", 19, 7), nullptr)
        << "every generate branch is compiled when the design is not elaborated";
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "GOOD_REAL12", 22, 7), nullptr)
        << "every generate branch is compiled when the design is not elaborated";
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "GOOD_0", 25, 7), nullptr)
        << "every generate branch is compiled when the design is not elaborated";
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "GOOD_STR_WITH_DOT", 28, 7), nullptr)
        << "every generate branch is compiled when the design is not elaborated";
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "GOOD_MINUS_STR", 31, 7), nullptr)
        << "every generate branch is compiled when the design is not elaborated";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
