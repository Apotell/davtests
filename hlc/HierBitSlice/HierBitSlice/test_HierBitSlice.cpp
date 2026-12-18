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

// Tests for HierBitSlice/dut.sv (module int_execute_stage):
//
// Inside the "generate for (lane = 0; lane < 2; lane++) begin : lane_alu_gen"
// block, "float32_t fp_operand;" declares a packed-struct-typed variable
// (fields: sign, exponent, significand). "fp_operand.significand[22:17]" is
// therefore a bit-slice (part-select) applied through a hierarchical (dot)
// member reference: the select's base expression is not a bare variable but
// a reference into a struct member.
//
// Per IEEE 1800-2023 ss.11.5.1 "Vector bit-select and part-select
// addressing", a part-select "expr[msb:lsb]" applied to any addressable
// expression -- including a hierarchical/member-select expression such as
// "fp_operand.significand" -- is a valid part-select whose base is that
// hierarchical expression, and per ss.7.2.1 struct members are selected
// with the "." operator. This test locates that construct (inside the
// "else" branch of the reciprocal-estimate always_comb: the cast expression
// "8'((fp_operand.significand[22:17] == 0))") and confirms it is modeled as
// a PartSelect whose prefix resolves to the "significand" member access on
// "fp_operand", with constant bounds 22 and 17.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_region.h>
#include <hldb/gen_scope.h>
#include <hldb/gen_scope_array.h>
#include <hldb/if_else.h>
#include <hldb/if_stmt.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/part_select.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>

#include <vector>

namespace hlc {
namespace {

// Recursively walks the small subset of statement/expression node kinds
// that can appear on the path from an "always_comb" body down to
// "fp_operand.significand[22:17]" in this file, and collects every
// PartSelect encountered along the way.
void CollectPartSelects(const hldb::Any *node, std::vector<const hldb::PartSelect *> *out) {
  if (node == nullptr) {
    return;
  }
  switch (node->getAnyType()) {
    case hldb::AnyType::PartSelect: {
      const hldb::PartSelect *const ps = static_cast<const hldb::PartSelect *>(node);
      out->emplace_back(ps);
      CollectPartSelects(ps->getPrefix(), out);
    } break;
    case hldb::AnyType::Begin: {
      const hldb::Begin *const blk = static_cast<const hldb::Begin *>(node);
      if (blk->getStmts() != nullptr) {
        for (const hldb::Any *const stmt : *blk->getStmts()) {
          CollectPartSelects(stmt, out);
        }
      }
    } break;
    case hldb::AnyType::IfStmt: {
      const hldb::IfStmt *const ifs = static_cast<const hldb::IfStmt *>(node);
      CollectPartSelects(ifs->getCondition(), out);
      CollectPartSelects(ifs->getStmt(), out);
    } break;
    case hldb::AnyType::IfElse: {
      const hldb::IfElse *const ifs = static_cast<const hldb::IfElse *>(node);
      CollectPartSelects(ifs->getCondition(), out);
      CollectPartSelects(ifs->getStmt(), out);
      CollectPartSelects(ifs->getElseStmt(), out);
    } break;
    case hldb::AnyType::Assignment: {
      const hldb::Assignment *const assign = static_cast<const hldb::Assignment *>(node);
      CollectPartSelects(assign->getLhs(), out);
      CollectPartSelects(assign->getRhs(), out);
    } break;
    case hldb::AnyType::Operation: {
      const hldb::Operation *const op = static_cast<const hldb::Operation *>(node);
      if (op->getOperands() != nullptr) {
        for (const hldb::Any *const operand : *op->getOperands()) {
          CollectPartSelects(operand, out);
        }
      }
    } break;
    case hldb::AnyType::NamedArgument: {
      const hldb::NamedArgument *const na = static_cast<const hldb::NamedArgument *>(node);
      CollectPartSelects(na->getHighConn(), out);
    } break;
    case hldb::AnyType::RefObj: {
      const hldb::RefObj *const ro = static_cast<const hldb::RefObj *>(node);
      if (ro->getPathElems() != nullptr) {
        for (hldb::Any *elem : *ro->getPathElems()) {
          CollectPartSelects(elem, out);
        }
      }
    } break;
    default: break;
  }
}

}  // namespace

class HierBitSliceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "HierBitSlice.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("int_execute_stage", m_design->getAllModules());
  }

  // Returns the "lane_alu_gen" generate-for body, or nullptr if it cannot be
  // located. This design is not elaborated (no -d inst), so there are no
  // per-lane GenScopes: the loop generate construct is a GenFor (inside the
  // "generate ... endgenerate" GenRegion) whose body is the generate block
  // (GenBlock) named "lane_alu_gen" (Sec 27.4), and the always_comb blocks
  // are among that block's processes (vpiProcess, Sec 37.85).
  static const hldb::GenBlock *getLaneAluGenBody() {
    const hldb::Module *const top = getTop();
    if (top == nullptr || top->getGenStmts() == nullptr) return nullptr;
    for (const hldb::Any *const gs : *top->getGenStmts()) {
      const hldb::GenRegion *const region = any_cast<hldb::GenRegion>(gs);
      if (region == nullptr || region->getStmts() == nullptr) continue;
      for (const hldb::Any *const item : *region->getStmts()) {
        const hldb::GenFor *const gf = any_cast<hldb::GenFor>(item);
        if (gf == nullptr || gf->getStmt() == nullptr) continue;
        const hldb::GenBlock *const body = gf->getStmt<hldb::GenBlock>();
        if ((body != nullptr) && (body->getName() == std::string_view{"lane_alu_gen"})) return body;
      }
    }
    return nullptr;
  }

  // Elaborated-model lookup, kept for when the design is elaborated:
  // static const hldb::GenScope *getLaneZeroScope() {
  //   const hldb::Module *const top = getTop();
  //   if (top == nullptr || top->getGenScopeArrays() == nullptr || top->getGenScopeArrays()->empty()) {
  //     return nullptr;
  //   }
  //   const hldb::GenScopeArray *const gsa = top->getGenScopeArrays()->at(0);
  //   if (gsa == nullptr || gsa->getGenScopes() == nullptr || gsa->getGenScopes()->empty()) {
  //     return nullptr;
  //   }
  //   return gsa->getGenScopes()->at(0);
  // }

  // Finds the PartSelect "fp_operand.significand[22:17]" by walking every
  // always process inside the lane_alu_gen generate-for body.
  static const hldb::PartSelect *findSignificandPartSelect() {
    const hldb::GenBlock *const body = getLaneAluGenBody();
    if (body == nullptr || body->getProcesses() == nullptr) {
      return nullptr;
    }
    std::vector<const hldb::PartSelect *> found;
    for (const hldb::Process *const process : *body->getProcesses()) {
      const hldb::Always *const alw = any_cast<hldb::Always>(process);
      if (alw == nullptr) {
        continue;
      }
      CollectPartSelects(alw->getStmt(), &found);
    }
    for (const hldb::PartSelect *const ps : found) {
      if (ps->getRange() == nullptr) {
        continue;
      }
      const hldb::Constant *const left = ps->getRange()->getLeftExpr<hldb::Constant>();
      const hldb::Constant *const right = ps->getRange()->getRightExpr<hldb::Constant>();
      if (left != nullptr && right != nullptr && left->getDecompile() == std::string_view{"22"} &&
          right->getDecompile() == std::string_view{"17"}) {
        return ps;
      }
    }
    return nullptr;
  }
};

// --- structural existence -------------------------------------------------

TEST_F(HierBitSliceTest, ModuleIntExecuteStageExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(HierBitSliceTest, LaneAluGenGenerateForScopeExists) { EXPECT_NE(getLaneAluGenBody(), nullptr); }

// --- fp_operand.significand[22:17] is a PartSelect over a member access ---

TEST_F(HierBitSliceTest, SignificandPartSelectHasBoundsTwentyTwoSeventeen) {
  const hldb::PartSelect *const ps = findSignificandPartSelect();
  ASSERT_NE(ps, nullptr);
  ASSERT_NE(ps->getRange(), nullptr);
  ASSERT_NE(ps->getRange()->getLeftExpr<hldb::Constant>(), nullptr);
  ASSERT_NE(ps->getRange()->getRightExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(ps->getRange()->getLeftExpr<hldb::Constant>()->getDecompile(), std::string_view{"22"});
  EXPECT_EQ(ps->getRange()->getRightExpr<hldb::Constant>()->getDecompile(), std::string_view{"17"});
}

TEST_F(HierBitSliceTest, SignificandPartSelectPrefixReferencesSignificandMember) {
  const hldb::PartSelect *const ps = findSignificandPartSelect();
  ASSERT_NE(ps, nullptr);
  ASSERT_NE(ps->getPrefix(), nullptr);
  const hldb::RefObj *const prefixRef = ps->getPrefix<hldb::RefObj>();
  EXPECT_EQ(prefixRef->getName(), std::string_view{"significand"});
}

// IEEE 1800-2023 Sec 6.10 declares an implicit net only for an undeclared name that is the target of a
// continuous assignment or appears in a port connection. Any other use of a name declared nowhere in
// scope is an error, here reported as CompUndefinedVariable at each use.
TEST_F(HierBitSliceTest, ReportsUndefinedVariables) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "FLOAT32_EXP_WIDTH", 4, 9), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "FLOAT32_SIG_WIDTH", 5, 9), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "NUM_VECTOR_LANES", 51, 18), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_ASHR", 209, 61), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_ASHR", 243, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_SHR", 244, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_SHL", 245, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_MOVE", 246, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_OR", 247, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CLZ", 248, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CTZ", 249, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_AND", 250, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_XOR", 251, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_ADD_I", 252, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_SUB_I", 253, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CMPEQ_I", 254, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CMPNE_I", 255, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CMPGT_I", 256, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CMPGE_I", 257, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CMPLT_I", 258, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CMPLE_I", 259, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CMPGT_U", 260, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CMPGE_U", 261, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CMPLT_U", 262, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_CMPLE_U", 263, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_SEXT8", 264, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_SEXT16", 265, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_SHUFFLE", 266, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_GETLANE", 267, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "OP_RECIPROCAL", 268, 21), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "PIPE_INT_ARITH", 279, 43), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "BRANCH_ERET", 282, 42), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "BRANCH_ZERO", 295, 17), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "BRANCH_NOT_ZERO", 301, 17), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "BRANCH_ALWAYS", 307, 17), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "BRANCH_CALL_OFFSET", 308, 17), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "BRANCH_CALL_REGISTER", 309, 17), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "BRANCH_REGISTER", 310, 17), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "BRANCH_ERET", 311, 17), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "BRANCH_CALL_REGISTER", 333, 13), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "BRANCH_REGISTER", 334, 13), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "BRANCH_ERET", 335, 13), nullptr);
}

TEST_F(HierBitSliceTest, UnresolvedNamesAreReported) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "trap_cause_t", 16, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "register_idx_t", 20, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "register_idx_t", 22, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "register_idx_t", 24, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "register_idx_t", 26, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "register_idx_t", 29, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "alu_op_t", 30, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "mask_src_t", 31, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "op1_src_t", 32, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "op2_src_t", 33, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "branch_type_t", 37, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "pipeline_sel_t", 39, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "memory_op_t", 41, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "subcycle_t", 44, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "control_register_t", 45, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "cache_op_t", 47, 5), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "vector_mask_t", 74, 12), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "local_thread_idx_t", 75, 12), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "subcycle_t", 78, 12), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "vector_mask_t", 60, 11), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "local_thread_idx_t", 63, 11), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "subcycle_t", 64, 11), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "local_thread_idx_t", 68, 11), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "reciprocal_rom", 214, 13), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
}

TEST_F(HierBitSliceTest, ReportsCompUsedBeforeDeclared) {
  EXPECT_NE(findEvent(EventType::CompUsedBeforeDeclared, std::string_view("scalar_t"), 9, 5), nullptr)
      << "scalar_t at dut.sv:9";
  EXPECT_NE(findEvent(EventType::CompUsedBeforeDeclared, std::string_view("scalar_t"), 35, 5), nullptr)
      << "scalar_t at dut.sv:35";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
