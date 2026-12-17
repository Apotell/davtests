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

// Tests for dut.sv (tags: DoubleLoop)
//   module constpower1(ys, yu);
//     output [2:0] ys, yu;
//     genvar i, j;
//     generate
//       for (i = 0; i < 2; i = i+1)
//         for (j = 0; j < 2; j = j+1) begin:W
//           assign ys = i + j;
//         end
//     endgenerate
//   endmodule
//   (constpower2..constpower5 are the same nested loop_generate_construct,
//    varying which of the two for-loops has an explicit begin-end wrapping
//    its body and whether that block is named)
//
// What to check and why (IEEE 1800-2023 27.4 "Loop generate constructs",
// checked before any test code was written):
//   "loop_generate_construct ::= for ( genvar_initialization ; genvar_
//   expression ; genvar_iteration ) generate_block" and "genvar_
//   initialization ::= [ genvar ] genvar_identifier = constant_expression".
//   Unlike a procedural for-loop (12.7.1), the genvar is NOT declared inline
//   in the loop header here -- dut.sv declares "genvar i, j;" as a separate
//   genvar_declaration at module scope, so both are genvars (GenVar, 37.12
//   vpiGenVar) parented directly to the enclosing module, not to the
//   for-loop's own scope.
//
//   "generate_block ::= generate_item | [ generate_block_identifier : ]
//   begin [ : generate_block_identifier ] { generate_item } end
//   [ : generate_block_identifier ]" -- so when the loop body is a single
//   generate_item (here, a single continuous_assign), the begin-end is
//   optional, but the body is still a generate block (27.4: "the generate
//   block" of the loop; 27.5: "even if the begin-end keywords are absent, it
//   is still a generate block") -- so in both cases the for-loop's body is a
//   GenBlock holding the generate_item(s): an implicit, unnamed one when
//   begin-end is absent, the explicit (possibly named) block otherwise.
//
//   Also (IEEE 1800-2023 6.8): "output [2:0] ys, yu" have no net_type
//   keyword and no explicit data type, so per 23.2.2.3 they default to
//   implicit nets (vpiWire), not Variables -- not the focus of this file,
//   so not asserted on beyond being out of scope.
//
// What is checked (per module, structural shape mirrors 12.7.1--for.sv's
// ForStmt shape: getForInitStmts()/getCondition()/getForIncStmts()/getStmt()
// -- GenFor for the generate-for construct):
//   - all 5 modules exist and each has the genvars "i" and "j" as GenVars
//     at module scope (27.4), never inside the GenFor's own scope
//   - constpower1: outer GenFor (i=0; i<2; i=i+1) has no begin-end, so its
//     body is an implicit GenBlock whose single item is the inner GenFor
//     (j=0; j<2; j=j+1); the inner body is the named GenBlock "W" holding
//     the ContAssign "ys = i + j"
//   - constpower2: outer GenFor has no begin (implicit GenBlock holding
//     the inner GenFor); inner GenFor's body is an unnamed explicit
//     GenBlock holding the ContAssign
//   - constpower3: outer GenFor's body is an unnamed GenBlock holding the
//     inner GenFor; inner GenFor has no begin (implicit GenBlock holding
//     the ContAssign)
//   - constpower4: both outer and inner GenFor wrap their bodies in
//     unnamed begin-end blocks (GenBlocks)
//   - constpower5: neither GenFor uses begin-end; each body is an implicit
//     GenBlock holding the single item (inner GenFor / ContAssign)
//   - for each module, the outer/inner GenFor's own genvars (getGenVars())
//     are empty/null -- confirming i and j live at module scope, not in the
//     loop (contrast with an inline "for (genvar i = 0; ...)", which the
//     GenFor itself declares)
//   - the innermost ContAssign is "ys = i + j": LHS RefObj "ys",
//     RHS Operation(vpiAddOp) over RefObj "i" and RefObj "j"
//
// What is NOT checked and why:
//   - the elaborated/unrolled instances of the generate-for (2x2 = 4
//     iterations producing 4 distinct ContAssigns) are elaboration-phase
//     concepts; this file only checks the single generate_block template
//     built at parse/db time (-d db -d ast, no full elaboration pass)
//   - implicit-net modeling of "ys"/"yu" ports is out of scope here
//   - the exact default name (genblk1, ...) assigned to the unnamed
//     generate blocks per 27.6 is not asserted -- only that a GenBlock
//     generate block exists -- to avoid over-specifying an
//     implementation-dependent numbering detail not central to this test

#include <hlc/Common/Session.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_region.h>
#include <hldb/gen_var.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/primitive.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

#include <vector>

namespace hlc {

class DoubleLoopTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "DoubleLoop.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // Outer GenFor: module->getGenStmts() -> GenRegion (generate ... endgenerate) -> its GenFor item
  static const hldb::GenFor *getOuterGenFor(std::string_view moduleName) {
    const hldb::Module *const m = getModule(moduleName);
    if (m == nullptr || m->getGenStmts() == nullptr) return nullptr;
    for (const hldb::Any *const stmt : *m->getGenStmts()) {
      const hldb::GenRegion *const region = any_cast<hldb::GenRegion>(stmt);
      if (region == nullptr || region->getStmts() == nullptr) continue;
      for (const hldb::Any *const item : *region->getStmts()) {
        const hldb::GenFor *const outer = any_cast<hldb::GenFor>(item);
        if (outer != nullptr) return outer;
      }
    }
    return nullptr;
  }

  // 27.4/27.5: a loop generate's body is always a generate block (GenBlock).
  static const hldb::GenBlock *getBody(const hldb::GenFor *loop) {
    return (loop == nullptr) ? nullptr : loop->getStmt<hldb::GenBlock>();
  }

  template <typename C>
  static void collectItems(const C *items, std::vector<const hldb::Any *> *out) {
    if (items == nullptr) return;
    for (const hldb::Any *const item : *items) out->emplace_back(item);
  }

  // The single item of a generate block, or nullptr if it holds anything else. IEEE 1800-2023 Sec 37.85
  // lists the items of a gen scope by kind (continuous assignments, processes, primitives, instances) and,
  // as in a module, the nested generate constructs (vpiGenStmt).
  template <typename T>
  static const T *getSoleItem(const hldb::GenBlock *block) {
    if (block == nullptr) return nullptr;
    std::vector<const hldb::Any *> items;
    collectItems(block->getContAssigns(), &items);
    collectItems(block->getProcesses(), &items);
    collectItems(block->getPrimitives(), &items);
    collectItems(block->getRefInstances(), &items);
    collectItems(block->getGenStmts(), &items);
    collectItems(block->getStmts(), &items);
    return (items.size() == 1u) ? any_cast<T>(items.front()) : nullptr;
  }

  // Verifies the genvar_initialization/genvar_expression/genvar_iteration
  // shape common to both the outer (var, bound) and inner (var, bound)
  // GenFor loops: "<var> = 0; <var> < <bound>; <var> = <var>+1".
  static void CheckLoopHeader(const hldb::GenFor *loop, std::string_view var) {
    ASSERT_NE(loop, nullptr);

    ASSERT_NE(loop->getForInitStmts(), nullptr);
    ASSERT_EQ(loop->getForInitStmts()->size(), 1u);
    const hldb::Assignment *const init = any_cast<hldb::Assignment>(loop->getForInitStmts()->at(0));
    ASSERT_NE(init, nullptr) << "genvar_initialization should be an Assignment";
    const hldb::RefObj *const initLhs = init->getLhs<hldb::RefObj>();
    ASSERT_NE(initLhs, nullptr) << "'" << var << "' is predeclared via 'genvar', so init LHS should be a RefObj";
    EXPECT_EQ(initLhs->getName(), var);
    EXPECT_NE(initLhs->getActual<hldb::GenVar>(), nullptr);
    const hldb::Constant *const initRhs = init->getRhs<hldb::Constant>();
    ASSERT_NE(initRhs, nullptr);
    EXPECT_EQ(initRhs->getDecompile(), "0");

    const hldb::Operation *const cond = loop->getCondition<hldb::Operation>();
    ASSERT_NE(cond, nullptr) << "genvar_expression is not an Operation";
    EXPECT_EQ(cond->getOpType(), vpiLtOp);
    ASSERT_NE(cond->getOperands(), nullptr);
    ASSERT_EQ(cond->getOperands()->size(), 2u);
    const hldb::RefObj *const condLhs = any_cast<hldb::RefObj>(cond->getOperands()->at(0));
    ASSERT_NE(condLhs, nullptr);
    EXPECT_EQ(condLhs->getName(), var);
    const hldb::Constant *const condRhs = any_cast<hldb::Constant>(cond->getOperands()->at(1));
    ASSERT_NE(condRhs, nullptr);
    EXPECT_EQ(condRhs->getDecompile(), "2");

    ASSERT_NE(loop->getForIncStmts(), nullptr);
    ASSERT_EQ(loop->getForIncStmts()->size(), 1u);
    const hldb::Assignment *const inc = any_cast<hldb::Assignment>(loop->getForIncStmts()->at(0));
    ASSERT_NE(inc, nullptr) << "genvar_iteration '" << var << " = " << var << "+1' should be an Assignment";
    EXPECT_TRUE(inc->getBlocking());
    const hldb::RefObj *const incLhs = inc->getLhs<hldb::RefObj>();
    ASSERT_NE(incLhs, nullptr);
    EXPECT_EQ(incLhs->getName(), var);
    const hldb::Operation *const incRhs = inc->getRhs<hldb::Operation>();
    ASSERT_NE(incRhs, nullptr);
    EXPECT_EQ(incRhs->getOpType(), vpiAddOp);
    ASSERT_NE(incRhs->getOperands(), nullptr);
    ASSERT_EQ(incRhs->getOperands()->size(), 2u);
    const hldb::RefObj *const incRhsVar = any_cast<hldb::RefObj>(incRhs->getOperands()->at(0));
    ASSERT_NE(incRhsVar, nullptr);
    EXPECT_EQ(incRhsVar->getName(), var);
    const hldb::Constant *const incRhsOne = any_cast<hldb::Constant>(incRhs->getOperands()->at(1));
    ASSERT_NE(incRhsOne, nullptr);
    EXPECT_EQ(incRhsOne->getDecompile(), "1");

    // 27.5/27.4: the genvar lives at module scope (predeclared), not in an
    // implicit scope owned by this particular for-loop.
    EXPECT_TRUE(loop->getGenVars() == nullptr || loop->getGenVars()->empty())
        << "no inline 'genvar' declaration in the loop header -- the GenFor should not own '" << var << "'";
  }

  // Verifies the innermost body: "assign ys = i + j;"
  static void CheckAssignYsIPlusJ(const hldb::ContAssign *ca) {
    ASSERT_NE(ca, nullptr);
    const hldb::RefObj *const lhs = ca->getLhs<hldb::RefObj>();
    ASSERT_NE(lhs, nullptr);
    EXPECT_EQ(lhs->getName(), "ys");
    const hldb::Operation *const rhs = ca->getRhs<hldb::Operation>();
    ASSERT_NE(rhs, nullptr);
    EXPECT_EQ(rhs->getOpType(), vpiAddOp);
    ASSERT_NE(rhs->getOperands(), nullptr);
    ASSERT_EQ(rhs->getOperands()->size(), 2u);
    const hldb::RefObj *const opI = any_cast<hldb::RefObj>(rhs->getOperands()->at(0));
    ASSERT_NE(opI, nullptr);
    EXPECT_EQ(opI->getName(), "i");
    const hldb::RefObj *const opJ = any_cast<hldb::RefObj>(rhs->getOperands()->at(1));
    ASSERT_NE(opJ, nullptr);
    EXPECT_EQ(opJ->getName(), "j");
  }
};

// ---------------------------------------------------------------------------
// Module existence and genvar declarations (27.4: genvar -> GenVar,
// declared at module scope for every one of the 5 variants)
// ---------------------------------------------------------------------------
TEST_F(DoubleLoopTest, AllFiveModulesExist) {
  EXPECT_NE(getModule("constpower1"), nullptr);
  EXPECT_NE(getModule("constpower2"), nullptr);
  EXPECT_NE(getModule("constpower3"), nullptr);
  EXPECT_NE(getModule("constpower4"), nullptr);
  EXPECT_NE(getModule("constpower5"), nullptr);
}

TEST_F(DoubleLoopTest, EachModuleHasGenvarsIAndJ) {
  for (std::string_view name : {"constpower1", "constpower2", "constpower3", "constpower4", "constpower5"}) {
    const hldb::Module *const m = getModule(name);
    ASSERT_NE(m, nullptr) << name;
    ASSERT_NE(m->getGenVars(), nullptr) << "'genvar i, j;' should produce 2 GenVars in " << name;
    EXPECT_NE(hldb::findByName<hldb::GenVar>("i", m->getGenVars()), nullptr) << name << ": genvar 'i' not found";
    EXPECT_NE(hldb::findByName<hldb::GenVar>("j", m->getGenVars()), nullptr) << name << ": genvar 'j' not found";
  }
}

// ---------------------------------------------------------------------------
// constpower1: outer for has no begin around the inner for; inner for's
// body is "begin:W ... end" (named)
// ---------------------------------------------------------------------------
TEST_F(DoubleLoopTest, ConstPower1_OuterLoopHeader) {
  CheckLoopHeader(getOuterGenFor("constpower1"), "i");
}

TEST_F(DoubleLoopTest, ConstPower1_OuterBodyIsImplicitBlockHoldingInnerGenFor) {
  const hldb::GenFor *const outer = getOuterGenFor("constpower1");
  ASSERT_NE(outer, nullptr);
  const hldb::GenBlock *const body = getBody(outer);
  ASSERT_NE(body, nullptr) << "constpower1's outer for has no begin-end, but its body is still a generate block";
  EXPECT_TRUE(body->getName().empty());
  const hldb::GenFor *const inner = getSoleItem<hldb::GenFor>(body);
  ASSERT_NE(inner, nullptr) << "the implicit block's single item should be the inner GenFor";
  CheckLoopHeader(inner, "j");
}

TEST_F(DoubleLoopTest, ConstPower1_InnerBodyIsNamedBlockW) {
  const hldb::GenFor *const outer = getOuterGenFor("constpower1");
  ASSERT_NE(outer, nullptr);
  const hldb::GenFor *const inner = getSoleItem<hldb::GenFor>(getBody(outer));
  ASSERT_NE(inner, nullptr);
  const hldb::GenBlock *const w = getBody(inner);
  ASSERT_NE(w, nullptr) << "inner for's body should be the named 'begin:W ... end' block";
  EXPECT_EQ(w->getName(), "W");
  CheckAssignYsIPlusJ(getSoleItem<hldb::ContAssign>(w));
}

// ---------------------------------------------------------------------------
// constpower2: outer for has no begin; inner for's body is an unnamed
// "begin ... end"
// ---------------------------------------------------------------------------
TEST_F(DoubleLoopTest, ConstPower2_NestingShape) {
  const hldb::GenFor *const outer = getOuterGenFor("constpower2");
  CheckLoopHeader(outer, "i");
  ASSERT_NE(outer, nullptr);
  const hldb::GenFor *const inner = getSoleItem<hldb::GenFor>(getBody(outer));
  ASSERT_NE(inner, nullptr) << "constpower2's outer for has no begin-end: an implicit block holding the inner GenFor";
  CheckLoopHeader(inner, "j");
  const hldb::GenBlock *const body = getBody(inner);
  ASSERT_NE(body, nullptr) << "constpower2's inner for body is an unnamed begin-end";
  EXPECT_TRUE(body->getName().empty());
  CheckAssignYsIPlusJ(getSoleItem<hldb::ContAssign>(body));
}

// ---------------------------------------------------------------------------
// constpower3: outer for's body is an unnamed "begin ... end" wrapping the
// inner for; inner for has no begin
// ---------------------------------------------------------------------------
TEST_F(DoubleLoopTest, ConstPower3_NestingShape) {
  const hldb::GenFor *const outer = getOuterGenFor("constpower3");
  CheckLoopHeader(outer, "i");
  ASSERT_NE(outer, nullptr);
  const hldb::GenBlock *const body = getBody(outer);
  ASSERT_NE(body, nullptr) << "constpower3's outer for body is an unnamed begin-end";
  EXPECT_TRUE(body->getName().empty());
  const hldb::GenFor *const inner = getSoleItem<hldb::GenFor>(body);
  ASSERT_NE(inner, nullptr) << "the begin-end's single item should be the inner GenFor";
  CheckLoopHeader(inner, "j");
  CheckAssignYsIPlusJ(getSoleItem<hldb::ContAssign>(getBody(inner)));
}

// ---------------------------------------------------------------------------
// constpower4: both outer and inner for wrap their bodies in unnamed
// "begin ... end" blocks
// ---------------------------------------------------------------------------
TEST_F(DoubleLoopTest, ConstPower4_NestingShape) {
  const hldb::GenFor *const outer = getOuterGenFor("constpower4");
  CheckLoopHeader(outer, "i");
  ASSERT_NE(outer, nullptr);
  const hldb::GenBlock *const outerBody = getBody(outer);
  ASSERT_NE(outerBody, nullptr) << "constpower4's outer for body is an unnamed begin-end";
  const hldb::GenFor *const inner = getSoleItem<hldb::GenFor>(outerBody);
  ASSERT_NE(inner, nullptr);
  CheckLoopHeader(inner, "j");
  const hldb::GenBlock *const innerBody = getBody(inner);
  ASSERT_NE(innerBody, nullptr) << "constpower4's inner for body is also an unnamed begin-end";
  CheckAssignYsIPlusJ(getSoleItem<hldb::ContAssign>(innerBody));
}

// ---------------------------------------------------------------------------
// constpower5: neither for uses begin-end; each body is an implicit
// generate block holding the single item (27.4/27.5)
// ---------------------------------------------------------------------------
TEST_F(DoubleLoopTest, ConstPower5_NestingShape) {
  const hldb::GenFor *const outer = getOuterGenFor("constpower5");
  CheckLoopHeader(outer, "i");
  ASSERT_NE(outer, nullptr);
  const hldb::GenFor *const inner = getSoleItem<hldb::GenFor>(getBody(outer));
  ASSERT_NE(inner, nullptr) << "constpower5's outer for has no begin-end: an implicit block holding the inner GenFor";
  CheckLoopHeader(inner, "j");
  CheckAssignYsIPlusJ(getSoleItem<hldb::ContAssign>(getBody(inner)));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
