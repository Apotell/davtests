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

// Tests for tests/Yosys/various/constmsk_testmap.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: port declarations in a module whose list of ports is empty.
// Checked:
//   - 'module my_opt_reduce_or();' declares an empty list of ports, so the declarations of A (line 7) and Y (line
//     8) name no port of the list, which is an error (23.2.2.1): CompPortDeclarationNotInPortList, at each name
//   - (* techmap_celltype = "$reduce_or" *) belongs to the module (5.12); its value is a string
//   - The five parameters and their defaults (6.20.2)
//   - The functions count_nonconst_bits (returning integer) and has_const_one (13.4)
//   - The declarations of A and Y being rejected, the names A and Y used in the always procedure (lines 41, 45 and
//     46) are declared nowhere, and a procedural assignment declares no implicit net (6.10):
//     CompUndefinedVariable, at each use
//
// Source under test (line numbers match the .v file):
//    1  (* techmap_celltype = "$reduce_or" *)
//    2  module my_opt_reduce_or();
//    3      parameter A_SIGNED = 0;
//    4      parameter A_WIDTH = 1;
//    5      parameter Y_WIDTH = 1;
//    6
//    7      input [A_WIDTH-1:0] A;
//    8      output reg [Y_WIDTH-1:0] Y;
//    9
//   10      parameter _TECHMAP_CONSTMSK_A_ = 0;
//   11      parameter _TECHMAP_CONSTVAL_A_ = 0;
//   12
//   13      wire _TECHMAP_FAIL_ = count_nonconst_bits() == A_WIDTH;
//   14      wire [1024:0] _TECHMAP_DO_ = "proc;;";
//   15
//   16      function integer count_nonconst_bits;
//   17          integer i;
//   18          begin
//   19              count_nonconst_bits = 0;
//   20              for (i = 0; i < A_WIDTH; i=i+1)
//   21                  if (!_TECHMAP_CONSTMSK_A_[i])
//   22                      count_nonconst_bits = count_nonconst_bits+1;
//   23          end
//   24      endfunction
//   25
//   26      function has_const_one;
//   27          integer i;
//   28          begin
//   29              has_const_one = 0;
//   30              for (i = 0; i < A_WIDTH; i=i+1)
//   31                  if (_TECHMAP_CONSTMSK_A_[i] && _TECHMAP_CONSTVAL_A_[i] === 1'b1)
//   32                      has_const_one = 1;
//   33          end
//   34      endfunction
//   35
//   36      integer i;
//   37      reg [count_nonconst_bits()-1:0] tmp;
//   38
//   39      always @* begin
//   40          if (has_const_one()) begin
//   41              Y = 1;
//   42          end else begin
//   43              for (i = 0; i < A_WIDTH; i=i+1)
//   44                  if (!_TECHMAP_CONSTMSK_A_[i])
//   45                      tmp = {A[i], tmp[count_nonconst_bits()-1:1]};
//   46              Y = |tmp;
//   47          end
//   48      end
//   49  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/attribute.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/typespec.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysConstmskTestmapVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "constmsk_testmap.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 23.2.2.1: lines 7-8, a port declaration shall name a port of the list of ports, and the list is empty.
TEST_F(YosysConstmskTestmapVTest, ReportsCompPortDeclarationNotInPortList) {
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("A"), 7, 25), nullptr)
      << "23.2.2.1: A (line 7) is not in the list of ports";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("Y"), 8, 30), nullptr)
      << "23.2.2.1: Y (line 8) is not in the list of ports";
}

// 6.10: lines 41, 45 and 46, 'Y = 1;', 'tmp = {A[i], ...};', 'Y = |tmp;' -- A and Y are declared nowhere,
// since their port declarations are rejected; no implicit net is declared in a procedure.
TEST_F(YosysConstmskTestmapVTest, ReportsCompUndefinedVariable) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("Y"), 41, 13), nullptr)
      << "6.10: Y, assigned at line 41, is not declared";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 45, 28), nullptr)
      << "6.10: A, read at line 45, is not declared";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("Y"), 46, 13), nullptr)
      << "6.10: Y, assigned at line 46, is not declared";
}

// 5.12: line 1, '(* techmap_celltype = "$reduce_or" *)' -- belongs to the module declaration it precedes.
TEST_F(YosysConstmskTestmapVTest, ModuleAttribute) {
  const hldb::Module *const module = getModule("my_opt_reduce_or");
  ASSERT_NE(module, nullptr) << "module 'my_opt_reduce_or' not found";
  const hldb::Attribute *const attribute =
      hldb::findByName<hldb::Attribute>("techmap_celltype", module->getAttributes());
  ASSERT_NE(attribute, nullptr) << "5.12: the attribute techmap_celltype belongs to the module";
  const hldb::Constant *const value = attribute->getValue<hldb::Constant>();
  ASSERT_NE(value, nullptr) << "5.12: the attribute has a constant value";
  EXPECT_EQ(value->getConstType(), vpiStringConst) << "5.9: the value is a string literal";
  EXPECT_EQ(value->getDecompile(), std::string_view("\"$reduce_or\"")) << "5.12: the value of the attribute";
}

// 6.20.2: lines 3-5 and 10-11, the parameters and their defaults.
TEST_F(YosysConstmskTestmapVTest, Parameters) {
  const hldb::Module *const module = getModule("my_opt_reduce_or");
  ASSERT_NE(module, nullptr) << "module 'my_opt_reduce_or' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"A_SIGNED", "0"},
      {"A_WIDTH", "1"},
      {"Y_WIDTH", "1"},
      {"_TECHMAP_CONSTMSK_A_", "0"},
      {"_TECHMAP_CONSTVAL_A_", "0"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_FALSE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is not a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

// 13.4: lines 16-34, 'function integer count_nonconst_bits;' and 'function has_const_one;'
TEST_F(YosysConstmskTestmapVTest, Functions) {
  const hldb::Module *const module = getModule("my_opt_reduce_or");
  ASSERT_NE(module, nullptr) << "module 'my_opt_reduce_or' not found";
  const hldb::Function *const count = hldb::findByName<hldb::Function>("count_nonconst_bits", module->getTaskFuncs());
  ASSERT_NE(count, nullptr) << "13.4: the function count_nonconst_bits of the module";
  const hldb::Typespec *const integer = hldb::getTypespec(count->getReturn());
  ASSERT_NE(integer, nullptr) << "count_nonconst_bits has no return type";
  EXPECT_EQ(integer->getAnyType(), hldb::AnyType::IntegerTypespec) << "13.4: count_nonconst_bits returns integer";
  EXPECT_NE(hldb::findByName<hldb::Function>("has_const_one", module->getTaskFuncs()), nullptr)
      << "13.4: the function has_const_one of the module";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
