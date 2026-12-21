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

// Tests for tests/HierPathSelect/dut.sv:
//
//   module dut2 #() ();
//   typedef struct packed {
//     logic [5:0] q;
//     logic [2:0] size;
//   } struct_typedef;
//   struct_typedef read_buf;
//
//   assign read_buf.q[1] = 1'b1;
//
//   wire [1:0] sz;
//   assign sz = read_buf.size[1:0];
//   endmodule
//
// "read_buf.q[1]" reaches the packed field "q" of "read_buf" via a
// hierarchical path (RefObj "read_buf" -> member "q") and then bit-selects
// one bit of that field with "[1]" -- the select is applied *after* the
// hierarchical path, the same ordering as HierPathPackedStruct's
// "a.pair[0]" (contrast with HierPathPackedArrayNet/HierPathPackedVar,
// where the select is applied to the base name before the hierarchical
// descent).
//
// Note: "read_buf" carries no net-type keyword, so per IEEE 1800-2023
// Sec 6.7/6.8 it must be modeled as a Variable. A variable may be written by
// one continuous assignment (Sec 6.5), so the assignment to read_buf.q[1] is
// legal.
//
// "read_buf.size[1:0]" selects bits of the member "size". size is also the
// name of a built-in array method (Sec 7.5.1), which may be called without
// parentheses, but a method call is never followed by a select (Annex A.8.4:
// a function call is a primary with no select), so this is a member followed
// by a part-select, not a call of size.
//
// Checked:
//   - module "dut2" exists, has a Variable "read_buf" (not a Net) typed
//     via a packed struct typespec with the fields "q" and "size"
//   - module has two ContAssigns: one whose LHS is the path
//     ["read_buf", BitSelect{ prefix: "q", index: 1 }] and whose RHS is
//     Constant "1"; one whose LHS is the net "sz" and whose RHS is the path
//     ["read_buf", PartSelect{ prefix: "size", range: 1:0 }], "size" bound
//     to the struct member

#include <hlc/Common/Session.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/part_select.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/struct.h>
#include <hldb/typespec_member.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string>
#include <string_view>

namespace hlc {

class HierPathSelectTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "HierPathSelect.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getDut2() { return hldb::findByDefName<hldb::Module>("dut2", m_design->getAllModules()); }

  // The continuous assignment whose target is the declaration `target`: the LHS reference, or
  // the head of the LHS path (read_buf in read_buf.q[1]), is bound to it.
  static const hldb::ContAssign *getAssignTo(std::string_view target) {
    const hldb::Module *const mod = getDut2();
    if ((mod == nullptr) || (mod->getContAssigns() == nullptr)) return nullptr;
    for (const hldb::ContAssign *const ca : *mod->getContAssigns()) {
      const hldb::RefObj *lhs = ca->getLhs<hldb::RefObj>();
      if ((lhs != nullptr) && (lhs->getPathElems() != nullptr) && !lhs->getPathElems()->empty()) {
        lhs = any_cast<hldb::RefObj>(lhs->getPathElems()->front());
      }
      const hldb::Any *const actual = (lhs != nullptr) ? lhs->getActual() : nullptr;
      if ((actual != nullptr) && (actual->getName() == target)) return ca;
    }
    return nullptr;
  }
};

TEST_F(HierPathSelectTest, ModuleExists) { EXPECT_NE(getDut2(), nullptr); }

TEST_F(HierPathSelectTest, ReadBufIsVariableNotNet) {
  // Per IEEE 1800-2023 Sec 6.7/6.8: no net-type keyword means "read_buf"
  // must be modeled as a Variable, never a Net.
  const hldb::Module *const mod = getDut2();
  ASSERT_NE(mod, nullptr);
  const hldb::Variable *const asVar = hldb::findByName<hldb::Variable>("read_buf", mod->getVariables());
  EXPECT_NE(asVar, nullptr) << "'read_buf' has no net-type keyword and must be modeled as a Variable";
  const hldb::Net *const asNet = hldb::findByName<hldb::Net>("read_buf", mod->getNets());
  EXPECT_EQ(asNet, nullptr) << "'read_buf' must not be modeled as a Net (no net-type keyword given)";
}

TEST_F(HierPathSelectTest, HasTwoContAssigns) {
  const hldb::Module *const mod = getDut2();
  ASSERT_NE(mod, nullptr);
  ASSERT_NE(mod->getContAssigns(), nullptr);
  EXPECT_EQ(mod->getContAssigns()->size(), 2u);
}

TEST_F(HierPathSelectTest, LhsIsHierPathThenBitSelect) {
  const hldb::ContAssign *const ca = getAssignTo("read_buf");
  ASSERT_NE(ca, nullptr) << "no continuous assignment to read_buf.q[1]";

  ASSERT_NE(ca->getLhs(), nullptr);
  // 'read_buf.q[1]' is a hierarchical path whose last element is the bit-select (HLDB's
  // hierarchical-path convention.
  // path elements RefObj "read_buf" (the variable) and BitSelect "q[1]" (prefix RefObj "q" ->
  // the struct member, index 1).
  const hldb::RefObj *const path = ca->getLhs<hldb::RefObj>();
  ASSERT_NE(path, nullptr) << "'read_buf.q[1]' LHS should be a hierarchical path RefObj";
  EXPECT_EQ(path->getName(), std::string_view("q"));
  EXPECT_EQ(path->getDecompile(), std::string_view{"read_buf.q[1]"});
  ASSERT_NE(path->getPathElems(), nullptr);
  ASSERT_EQ(path->getPathElems()->size(), 2u);
  const hldb::RefObj *const head = any_cast<hldb::RefObj>(path->getPathElems()->at(0));
  ASSERT_NE(head, nullptr);
  EXPECT_EQ(head->getName(), std::string_view{"read_buf"});
  EXPECT_NE(head->getActual(), nullptr) << "'read_buf' should resolve to the variable";
  const hldb::BitSelect *const bsel = any_cast<hldb::BitSelect>(path->getPathElems()->at(1));
  ASSERT_NE(bsel, nullptr) << "'q[1]' should be a BitSelect (q is a packed vector)";
  ASSERT_NE(bsel->getPrefix(), nullptr);
  const hldb::RefObj *const member = bsel->getPrefix<hldb::RefObj>();
  ASSERT_NE(member, nullptr);
  EXPECT_EQ(member->getName(), std::string_view{"q"});
  ASSERT_NE(member->getActual(), nullptr);
  EXPECT_NE(member->getActual<hldb::TypespecMember>(), nullptr) << "'q' should resolve to the struct member";
  ASSERT_NE(bsel->getIndex(), nullptr);
  const hldb::Constant *const idx = bsel->getIndex<hldb::Constant>();
  ASSERT_NE(idx, nullptr);
  EXPECT_EQ(idx->getDecompile(), std::string_view{"1"});

  // Previous BitSelect-of-path version:
  // const hldb::BitSelect *const bsel = ca->getLhs<hldb::BitSelect>();
  // ASSERT_NE(bsel, nullptr) << "'read_buf.q[1]' LHS should be a BitSelect";
  //
  // ASSERT_NE(bsel->getPrefix(), nullptr);
  // const hldb::RefObj *const prefix = bsel->getPrefix<hldb::RefObj>();
  // ASSERT_NE(prefix, nullptr) << "BitSelect prefix should be the hierarchical path RefObj 'read_buf.q'";
  // EXPECT_EQ(prefix->getName(), std::string_view{"read_buf.q"});
  // ASSERT_NE(prefix->getPathElems(), nullptr);
  // ASSERT_EQ(prefix->getPathElems()->size(), 2u);
  // EXPECT_EQ(prefix->getPathElems()->at(0)->getName(), std::string_view{"read_buf"});
  // EXPECT_EQ(prefix->getPathElems()->at(1)->getName(), std::string_view{"q"});
  //
  // ASSERT_NE(bsel->getIndex(), nullptr);
  // const hldb::Constant *const idx = bsel->getIndex<hldb::Constant>();
  // ASSERT_NE(idx, nullptr);
  // EXPECT_EQ(std::string(idx->getValue()), "1");

  ASSERT_NE(ca->getRhs(), nullptr);
  const hldb::Constant *const rhs = ca->getRhs<hldb::Constant>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(std::string(rhs->getValue()), "1");
}

TEST_F(HierPathSelectTest, MemberNamedSizeFollowedBySelectIsNotAMethodCall) {
  // read_buf.size[1:0]: size is the member of read_buf's struct, and [1:0] a part-select of it.
  // A built-in method call (size is one, Sec 7.5.1) is never followed by a select (Annex A.8.4).
  const hldb::Module *const mod = getDut2();
  ASSERT_NE(mod, nullptr);
  const hldb::Variable *const readBuf = hldb::findByName<hldb::Variable>("read_buf", mod->getVariables());
  ASSERT_NE(readBuf, nullptr);
  const hldb::Struct *const st = hldb::getReferenced<hldb::Struct>(readBuf->getTypespec());
  ASSERT_NE(st, nullptr) << "read_buf's type should be the packed struct";
  const hldb::TypespecMember *const sizeMember = hldb::findByName<hldb::TypespecMember>("size", st->getMembers());
  ASSERT_NE(sizeMember, nullptr) << "the struct should have the member 'size'";

  const hldb::ContAssign *const ca = getAssignTo("sz");
  ASSERT_NE(ca, nullptr) << "no continuous assignment to sz";
  const hldb::Net *const sz = hldb::findByName<hldb::Net>("sz", mod->getNets());
  ASSERT_NE(sz, nullptr);
  ASSERT_NE(ca->getLhs<hldb::RefObj>(), nullptr);
  EXPECT_EQ(ca->getLhs<hldb::RefObj>()->getActual(), sz);

  // The RHS is the path read_buf -> size[1:0], as for read_buf.q[1] above.
  ASSERT_NE(ca->getRhs(), nullptr);
  const hldb::RefObj *const path = ca->getRhs<hldb::RefObj>();
  ASSERT_NE(path, nullptr) << "'read_buf.size[1:0]' should be a hierarchical path RefObj, not a call";
  ASSERT_NE(path->getPathElems(), nullptr);
  ASSERT_EQ(path->getPathElems()->size(), 2u);

  const hldb::RefObj *const head = any_cast<hldb::RefObj>(path->getPathElems()->at(0));
  ASSERT_NE(head, nullptr);
  EXPECT_EQ(head->getName(), std::string_view{"read_buf"});
  EXPECT_EQ(head->getActual(), readBuf);

  const hldb::PartSelect *const psel = any_cast<hldb::PartSelect>(path->getPathElems()->at(1));
  ASSERT_NE(psel, nullptr) << "'size[1:0]' should be a PartSelect of the member size";
  const hldb::RefObj *const member = psel->getPrefix<hldb::RefObj>();
  ASSERT_NE(member, nullptr);
  EXPECT_EQ(member->getName(), std::string_view{"size"});
  EXPECT_EQ(member->getActual(), sizeMember) << "'size' should resolve to the struct member";

  ASSERT_NE(psel->getRange(), nullptr);
  const hldb::Constant *const left = psel->getRange()->getLeftExpr<hldb::Constant>();
  const hldb::Constant *const right = psel->getRange()->getRightExpr<hldb::Constant>();
  ASSERT_NE(left, nullptr);
  ASSERT_NE(right, nullptr);
  EXPECT_EQ(left->getDecompile(), std::string_view{"1"});
  EXPECT_EQ(right->getDecompile(), std::string_view{"0"});
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
