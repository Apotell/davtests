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

// Port declarations in a module whose list of ports is empty (IEEE 1800-2023 Sec 23.2.2.1):
//
//   (* techmap_celltype = "$reduce_or" *)
//   module my_opt_reduce_or();
//     parameter A_SIGNED = 0; parameter A_WIDTH = 1; parameter Y_WIDTH = 1;
//     input [A_WIDTH-1:0] A;          // line 7
//     output reg [Y_WIDTH-1:0] Y;     // line 8
//     parameter _TECHMAP_CONSTMSK_A_ = 0; parameter _TECHMAP_CONSTVAL_A_ = 0;
//     function integer count_nonconst_bits; ... endfunction
//     function has_const_one; ... endfunction
//     ...
//   endmodule
//
// A port declaration shall name a port of the list of ports, and module my_opt_reduce_or() has none:
// - CompPortDeclarationNotInPortList for A at line 7 and for Y at line 8.
// The names used after the rejected declarations are then undeclared (Undefined variable); those
// reports follow from the errors above and are not checked separately.
//
// Source: tests/Yosys/various/constmsk_testmap.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/attribute.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/typespec.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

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

TEST_F(YosysConstmskTestmapVTest, ReportsCompPortDeclarationNotInPortList) {
  // lines 7-8
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("A"), 7, 25), nullptr)
      << "A at line 7";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("Y"), 8, 30), nullptr)
      << "Y at line 8";
}

TEST_F(YosysConstmskTestmapVTest, ModuleAttribute) {
  // line 1: (* techmap_celltype = "$reduce_or" *) belongs to the module (Sec 5.12).
  const hldb::Module *const module = getModule("my_opt_reduce_or");
  ASSERT_NE(module, nullptr);
  const hldb::Attribute *const attribute =
      hldb::findByName<hldb::Attribute>("techmap_celltype", module->getAttributes());
  ASSERT_NE(attribute, nullptr) << "attribute 'techmap_celltype' not found";
  const hldb::Constant *const value = attribute->getValue<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getConstType(), vpiStringConst);
  EXPECT_EQ(value->getDecompile(), std::string_view("\"$reduce_or\""));
}

TEST_F(YosysConstmskTestmapVTest, Parameters) {
  // lines 3-5 and 10-11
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
    EXPECT_FALSE(parameter->getLocalParam()) << e.m_name;
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << e.m_name;
  }
}

TEST_F(YosysConstmskTestmapVTest, Functions) {
  // lines 16-34: function integer count_nonconst_bits; function has_const_one;
  const hldb::Module *const module = getModule("my_opt_reduce_or");
  ASSERT_NE(module, nullptr);
  const hldb::Function *const count = hldb::findByName<hldb::Function>("count_nonconst_bits", module->getTaskFuncs());
  ASSERT_NE(count, nullptr) << "function 'count_nonconst_bits' not found";
  const hldb::Typespec *const integer = hldb::getTypespec(count->getReturn());
  ASSERT_NE(integer, nullptr) << "count_nonconst_bits has no return type";
  EXPECT_EQ(integer->getAnyType(), hldb::AnyType::IntegerTypespec);
  EXPECT_NE(hldb::findByName<hldb::Function>("has_const_one", module->getTaskFuncs()), nullptr)
      << "function 'has_const_one' not found";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
