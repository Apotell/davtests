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

// Tests for tests/DecimalSize/dut.sv:
//
//   module gem_gxl();
//     parameter [31:0] p_edma_queues              = 32'd1;
//     ...
//     parameter p_edma_axi_access_pipeline_bits   = 4'd4;
//     ...
//     parameter p_edma_jumbo_max_length           = 14'd10240;
//     ...
//     parameter p_num_type1_screeners = 8'd0;
//     ...
//   endmodule
//   module gem_ss (); ... endmodule
//   module gem_top (); ... endmodule
//
// This file exercises IEEE 1800-2023 Sec 5.7.1 sized decimal-radix integer
// literals ("<size>'d<digits>") used as module parameter default values,
// across a wide range of explicit sizes (4, 8, 14, 32 bits). Per Sec 5.7.1
// a sized decimal literal's Constant must carry:
//   - vpiConstType == vpiDecConst (the 'd base was written explicitly)
//   - vpiSize == the literal's explicit size
//   - getValue() == the digit string as written
//   - getDecompile() == the full "<size>'d<digits>" form
//
// Checked:
//   - modules gem_gxl, gem_ss, gem_top all exist
//   - gem_gxl declares (non-local) parameters p_edma_queues,
//     p_edma_axi_access_pipeline_bits, p_edma_jumbo_max_length,
//     p_num_type1_screeners
//   - each parameter's default Expr is a sized decimal Constant
//     with the expected vpiConstType/size/value/decompile
//   - the generate loop variable m (line 848), never declared as a genvar,
//     is reported at each use in the loop header (ReportsUndefinedVariables)

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

#include <string>
#include <string_view>

namespace hlc {

class DecimalSizeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "DecimalSize.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::Module *getGemGxl() { return getModule("gem_gxl"); }

  static const hldb::Parameter *findParameter(const hldb::Module *m, std::string_view name) {
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Parameter>(name, m->getParameters());
  }
};

// ---------------------------------------------------------------------------
// Modules
// ---------------------------------------------------------------------------

TEST_F(DecimalSizeTest, ModuleGemGxlExists) { EXPECT_NE(getModule("gem_gxl"), nullptr); }
TEST_F(DecimalSizeTest, ModuleGemSsExists) { EXPECT_NE(getModule("gem_ss"), nullptr); }
TEST_F(DecimalSizeTest, ModuleGemTopExists) { EXPECT_NE(getModule("gem_top"), nullptr); }

// ---------------------------------------------------------------------------
// parameter [31:0] p_edma_queues = 32'd1;
// ---------------------------------------------------------------------------

TEST_F(DecimalSizeTest, PEdmaQueuesIsModuleParameterNotLocalParam) {
  const hldb::Module *const gxl = getGemGxl();
  ASSERT_NE(gxl, nullptr);
  ASSERT_NE(gxl->getParameters(), nullptr);
  const hldb::Parameter *queues = nullptr;
  for (const hldb::Any *const p : *gxl->getParameters()) {
    const hldb::Parameter *const param = any_cast<hldb::Parameter>(p);
    if (param != nullptr && param->getName() == "p_edma_queues") {
      queues = param;
      break;
    }
  }
  ASSERT_NE(queues, nullptr) << "'parameter [31:0] p_edma_queues' not found on module 'gem_gxl'";
  EXPECT_FALSE(queues->getLocalParam());
}

TEST_F(DecimalSizeTest, PEdmaQueuesDefaultIs32BitDecimalOne) {
  const hldb::Module *const gxl = getGemGxl();
  ASSERT_NE(gxl, nullptr);
  const hldb::Parameter *const param = findParameter(gxl, "p_edma_queues");
  ASSERT_NE(param, nullptr) << "default Parameter for 'p_edma_queues' not found";
  const hldb::Constant *const rhs = param->getExpr<hldb::Constant>();
  ASSERT_NE(rhs, nullptr) << "'p_edma_queues = 32'd1': default RHS must be a Constant";
  EXPECT_EQ(rhs->getConstType(), vpiDecConst) << "32'd1: constType should be decimal (vpiDecConst)";
  EXPECT_EQ(rhs->getSize(), 32);
  EXPECT_EQ(std::string(rhs->getValue()), std::string_view("1"));
  EXPECT_EQ(std::string(rhs->getDecompile()), std::string_view("32'd1"));
}

// ---------------------------------------------------------------------------
// parameter p_edma_axi_access_pipeline_bits = 4'd4;
// ---------------------------------------------------------------------------

TEST_F(DecimalSizeTest, PEdmaAxiAccessPipelineBitsDefaultIs4BitDecimalFour) {
  const hldb::Module *const gxl = getGemGxl();
  ASSERT_NE(gxl, nullptr);
  const hldb::Parameter *const param = findParameter(gxl, "p_edma_axi_access_pipeline_bits");
  ASSERT_NE(param, nullptr) << "default Parameter for 'p_edma_axi_access_pipeline_bits' not found";
  const hldb::Constant *const rhs = param->getExpr<hldb::Constant>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getConstType(), vpiDecConst) << "4'd4: constType should be decimal (vpiDecConst)";
  EXPECT_EQ(rhs->getSize(), 4);
  EXPECT_EQ(std::string(rhs->getValue()), std::string_view("4"));
  EXPECT_EQ(std::string(rhs->getDecompile()), std::string_view("4'd4"));
}

// ---------------------------------------------------------------------------
// parameter p_edma_jumbo_max_length = 14'd10240;
// ---------------------------------------------------------------------------

TEST_F(DecimalSizeTest, PEdmaJumboMaxLengthDefaultIs14BitDecimal10240) {
  const hldb::Module *const gxl = getGemGxl();
  ASSERT_NE(gxl, nullptr);
  const hldb::Parameter *const param = findParameter(gxl, "p_edma_jumbo_max_length");
  ASSERT_NE(param, nullptr) << "default Parameter for 'p_edma_jumbo_max_length' not found";
  const hldb::Constant *const rhs = param->getExpr<hldb::Constant>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getConstType(), vpiDecConst) << "14'd10240: constType should be decimal (vpiDecConst)";
  EXPECT_EQ(rhs->getSize(), 14);
  EXPECT_EQ(std::string(rhs->getValue()), std::string_view("10240"));
  EXPECT_EQ(std::string(rhs->getDecompile()), std::string_view("14'd10240"));
}

// ---------------------------------------------------------------------------
// parameter p_num_type1_screeners = 8'd0;
// ---------------------------------------------------------------------------

TEST_F(DecimalSizeTest, PNumType1ScreenersDefaultIs8BitDecimalZero) {
  const hldb::Module *const gxl = getGemGxl();
  ASSERT_NE(gxl, nullptr);
  const hldb::Parameter *const param = findParameter(gxl, "p_num_type1_screeners");
  ASSERT_NE(param, nullptr) << "default Parameter for 'p_num_type1_screeners' not found";
  const hldb::Constant *const rhs = param->getExpr<hldb::Constant>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getConstType(), vpiDecConst) << "8'd0: constType should be decimal (vpiDecConst)";
  EXPECT_EQ(rhs->getSize(), 8);
  EXPECT_EQ(std::string(rhs->getValue()), std::string_view("0"));
  EXPECT_EQ(std::string(rhs->getDecompile()), std::string_view("8'd0"));
}

// IEEE 1800-2023 Sec 27.4: the loop variable of a generate for is a genvar, and m in the loop header on
// line 848 is declared nowhere, so each use there is an error, here reported as CompUndefinedVariable.
// The uses inside the loop body (lines 854-865) are not asserted: whether the body is generated depends
// on p_edma_queues (grouped_params[1155:1124]) in gem_top, which is not settled without elaboration. The
// names connected to ports there and the target of the assign on line 865 are implicit nets (Sec 6.10).
TEST_F(DecimalSizeTest, ReportsUndefinedVariables) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 848, 15), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 848, 20), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 848, 43), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 848, 45), nullptr);
}

TEST_F(DecimalSizeTest, UnresolvedNamesAreReported) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "cdnsdru_datasync_v1", 851, 6), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "rx_q_flush_pclk", 854, 17), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 854, 36), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "drop_all_frames_rx_clk", 855, 17), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 855, 40), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "cdnsdru_datasync_v1", 859, 6), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "rx_q_flush_pclk", 862, 17), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 862, 37), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "limit_frames_size_rx_clk", 863, 17), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 863, 42), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "max_val_pclk", 865, 13), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 865, 32), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 865, 40), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "rx_q_flush_pclk", 865, 49), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 865, 70), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m", 865, 80), nullptr)
      << "the name is declared nowhere in scope; only an identifier alone on the left of a continuous assignment gets an implicit net (IEEE 1800-2023 6.10, 23.9)";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
