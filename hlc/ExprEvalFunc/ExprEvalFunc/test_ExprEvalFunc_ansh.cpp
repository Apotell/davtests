/*
 Copyright 2026 Apotell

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

// Constant evaluation of SystemVerilog system function calls (IEEE 1800-2023 Sec 11.2.1, Clause 20) with
// hldb::ExprEval, over the compiled model of tests/ExprEvalFunc/dut.sv.
//
// dut.sv declares one localparam per case. Its value is a system function call on typed arguments --
// $ln(2.718281828), $itor(byte'(-10)), $countbits(5'b10xzx, 1'bx), $size(p_x, 2), ... The data query and
// array query cases (Sec 20.6, 20.7) pass a localparam p_<case> of the queried type. Each row of kCases
// names one localparam; the test reduces the localparam's value (Parameter::getExpr()) with
// hldb::ExprEval and compares the resulting Constant with the row:
//   - its const type (vpiIntConst, vpiRealConst, ...),
//   - the kind of its typespec where the row gives one, and whether it is signed where the row gives it,
//   - its value text (vpiDecompile): compared as text (Check::Text), or as a real number (Check::Real).
//
// A row that is commented out (with the matching localparam in dut.sv) is a disabled case, or a case that is
// not valid SystemVerilog; its comment says which.

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/NumUtils.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/task_func.h>
#include <hldb/typespec.h>
#include <hldb/vpi_user.h>
#include <hldb/sv_vpi_user.h>

#include <cstdint>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>

namespace hlc {
namespace {

enum class Sign { Unchecked, Signed, Unsigned };

enum class Check {
  Text,  // the value text equals the row's value
  Real,  // the value text, read as a real number, equals the row's value read the same way
};

struct FunctionCase {
  std::string_view m_name;                  // localparam in dut.sv
  Check m_check = Check::Text;              // how the value is compared
  std::string_view m_value;                 // expected value text
  std::optional<hldb::AnyType> m_typespec;  // expected typespec kind; nullopt: not checked
  Sign m_sign = Sign::Unchecked;            // expected signedness of that typespec
  int32_t m_constType = 0;                  // expected vpiXxxConst
};

void PrintTo(const FunctionCase &c, std::ostream *os) { *os << c.m_name; }

// clang-format off
const FunctionCase kCases[] = {
    {std::string_view("countones_basic"), Check::Text, std::string_view("3"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $countones 101010
    {std::string_view("countones_xz"), Check::Text, std::string_view("2"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $countones 10xz1
    {std::string_view("isunknown_no"), Check::Text, std::string_view("0"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $isunknown 1010
    {std::string_view("isunknown_yes"), Check::Text, std::string_view("1"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $isunknown 10x0
    {std::string_view("onehot_true"), Check::Text, std::string_view("1"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $onehot 001000
    {std::string_view("onehot_false_multi"), Check::Text, std::string_view("0"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $onehot 001100
    {std::string_view("onehot_false_x"), Check::Text, std::string_view("0"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $onehot 00x000
    {std::string_view("onehot0_zero"), Check::Text, std::string_view("1"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $onehot0 000000
    {std::string_view("onehot0_one"), Check::Text, std::string_view("1"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $onehot0 000100
    {std::string_view("onehot0_multi"), Check::Text, std::string_view("0"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $onehot0 001100
    {std::string_view("countbits_ones"), Check::Text, std::string_view("3"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $countbits 10101
    {std::string_view("countbits_zeros"), Check::Text, std::string_view("2"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $countbits 10101
    {std::string_view("countbits_x"), Check::Text, std::string_view("2"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $countbits 10xzx
    {std::string_view("countbits_z"), Check::Text, std::string_view("2"), std::nullopt, Sign::Unchecked, vpiIntConst},  // $countbits 10xzz
    {std::string_view("AQ_Dimensions_Scalar"), Check::Text, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $dimensions
    {std::string_view("AQ_Dimensions_Packed2D"), Check::Text, std::string_view("2"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $dimensions
    {std::string_view("AQ_Dimensions_PackedUnpacked"), Check::Text, std::string_view("3"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $dimensions
    {std::string_view("AQ_Unpacked_None"), Check::Text, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $unpacked_dimensions
    {std::string_view("AQ_Unpacked_1D"), Check::Text, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $unpacked_dimensions
    {std::string_view("AQ_Unpacked_2D"), Check::Text, std::string_view("2"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $unpacked_dimensions
    {std::string_view("AQ_Left_Packed"), Check::Text, std::string_view("7"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $left
    {std::string_view("AQ_Left_Unpacked"), Check::Text, std::string_view("3"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $left
    {std::string_view("AQ_Right_Packed"), Check::Text, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $right
    {std::string_view("AQ_Low_Descending"), Check::Text, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $low
    {std::string_view("AQ_High_Descending"), Check::Text, std::string_view("7"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $high
    {std::string_view("AQ_Increment_Down"), Check::Text, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $increment; logic [7:0]: $left >= $right gives 1 (Sec 20.7)
    {std::string_view("AQ_Increment_Up"), Check::Text, std::string_view("-1"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $increment; logic [0:7]: $left < $right gives -1 (Sec 20.7)
    {std::string_view("AQ_Size_Packed2D_Dim0"), Check::Text, std::string_view("8"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $size
    {std::string_view("AQ_Size_Packed2D_Dim1"), Check::Text, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $size
    {std::string_view("AQ_Size_PackedUnpacked_Dim0"), Check::Text, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $size
    {std::string_view("AQ_Size_PackedUnpacked_Dim1"), Check::Text, std::string_view("2"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $size
    {std::string_view("AQ_Size_PackedUnpacked_Dim2"), Check::Text, std::string_view("8"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $size
    {std::string_view("DQ_Bits_Byte"), Check::Text, std::string_view("8"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $bits
    {std::string_view("DQ_Bits_Int"), Check::Text, std::string_view("32"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $bits
    {std::string_view("DQ_Bits_LogicScalar"), Check::Text, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $bits
    {std::string_view("DQ_Bits_LogicPacked"), Check::Text, std::string_view("8"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $bits
    {std::string_view("DQ_Bits_LogicPacked2D"), Check::Text, std::string_view("32"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $bits
    {std::string_view("DQ_TypeName_Int"), Check::Text, std::string_view("int"), hldb::AnyType::StringTypespec, Sign::Unchecked, vpiStringConst},  // $typename
    {std::string_view("DQ_TypeName_LogicPacked"), Check::Text, std::string_view("logic [7:0]"), hldb::AnyType::StringTypespec, Sign::Unchecked, vpiStringConst},  // $typename
    {std::string_view("DQ_IsUnbounded_Int"), Check::Text, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $isunbounded
    {std::string_view("DQ_IsUnbounded_Logic"), Check::Text, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $isunbounded
    {std::string_view("DQ_IsUnbounded_FixedArray1D"), Check::Text, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $isunbounded
    {std::string_view("DQ_IsUnbounded_FixedArray2D"), Check::Text, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $isunbounded
    {std::string_view("DQ_IsUnbounded_PackedAndUnpacked"), Check::Text, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $isunbounded
    {std::string_view("DQ_IsUnbounded_DynamicArray"), Check::Text, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $isunbounded
    {std::string_view("DQ_IsUnbounded_Queue"), Check::Text, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $isunbounded
    {std::string_view("DQ_IsUnbounded_Assoc"), Check::Text, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unchecked, vpiIntConst},  // $isunbounded
    {std::string_view("MathFunc1"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc2"), Check::Real, std::string_view("0.9999999998311266"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 2.718281828
    {std::string_view("MathFunc3"), Check::Real, std::string_view("2"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 100.0
    {std::string_view("MathFunc4"), Check::Real, std::string_view("3"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1000.0
    {std::string_view("MathFunc5"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc6"), Check::Real, std::string_view("2.718281828459045"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc7"), Check::Real, std::string_view("2"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 4.0
    {std::string_view("MathFunc8"), Check::Real, std::string_view("8"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 2.0 RealTypespec 3.0
    {std::string_view("MathFunc9"), Check::Real, std::string_view("3"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 3.7
    {std::string_view("MathFunc10"), Check::Real, std::string_view("5"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 5.9
    {std::string_view("MathFunc11"), Check::Real, std::string_view("4"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 3.2
    {std::string_view("MathFunc12"), Check::Real, std::string_view("6"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 5.1
    {std::string_view("MathFunc13"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc14"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.570796326
    {std::string_view("MathFunc15"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc16"), Check::Real, std::string_view("-1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 3.141592653
    {std::string_view("MathFunc17"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc18"), Check::Real, std::string_view("0.9999999992051033"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.785398163
    {std::string_view("MathFunc19"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc20"), Check::Real, std::string_view("0.5235987755982989"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.5
    {std::string_view("MathFunc21"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc22"), Check::Real, std::string_view("1.047197551196598"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.5
    {std::string_view("MathFunc23"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc24"), Check::Real, std::string_view("0.7853981633974483"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc25"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0 RealTypespec 1.0
    {std::string_view("MathFunc26"), Check::Real, std::string_view("0.7853981633974483"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0 RealTypespec 1.0
    {std::string_view("MathFunc27"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc28"), Check::Real, std::string_view("1.175201193643801"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc29"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc30"), Check::Real, std::string_view("1.543080634815244"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc31"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc32"), Check::Real, std::string_view("0.7615941559557649"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc33"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc34"), Check::Real, std::string_view("0.881373587019543"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc35"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc36"), Check::Real, std::string_view("1.316957896924817"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 2.0
    {std::string_view("MathFunc37"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc38"), Check::Real, std::string_view("0.5493061443340549"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.5
    {std::string_view("MathFunc39"), Check::Real, std::string_view("5"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 3.0 RealTypespec 4.0
    {std::string_view("MathFunc40"), Check::Real, std::string_view("10"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 6.0 RealTypespec 8.0
    {std::string_view("MathFunc41"), Check::Real, std::string_view("3"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 8.0
    {std::string_view("MathFunc001"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1
    {std::string_view("MathFunc002"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 2
    {std::string_view("MathFunc003"), Check::Real, std::string_view("2"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 3
    {std::string_view("MathFunc004"), Check::Real, std::string_view("2"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 4
    {std::string_view("MathFunc005"), Check::Real, std::string_view("3"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 7
    {std::string_view("MathFunc006"), Check::Real, std::string_view("3"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 8
    {std::string_view("MathFunc007"), Check::Real, std::string_view("4"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 15
    {std::string_view("MathFunc008"), Check::Real, std::string_view("4"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 16
    {std::string_view("MathFunc009"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc010"), Check::Real, std::string_view("0.9999999998311266"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 2.718281828
    {std::string_view("MathFunc011"), Check::Real, std::string_view("2.302585092994046"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 10.0
    {std::string_view("MathFunc012"), Check::Real, std::string_view("-0.6931471805599453"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.5
    {std::string_view("MathFunc013"), Check::Real, std::string_view("4.605170185988092"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 100.0
    {std::string_view("MathFunc014"), Check::Real, std::string_view("-inf"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    // {std::string_view("MathFunc015"), Check::Real, std::string_view("nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0 -- disabled case
    {std::string_view("MathFunc016"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc017"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 10.0
    {std::string_view("MathFunc018"), Check::Real, std::string_view("2"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 100.0
    {std::string_view("MathFunc019"), Check::Real, std::string_view("-1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.1
    {std::string_view("MathFunc020"), Check::Real, std::string_view("0.6989700043360189"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 5.0
    {std::string_view("MathFunc021"), Check::Real, std::string_view("-inf"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    // {std::string_view("MathFunc022"), Check::Real, std::string_view("nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -10.0 -- disabled case
    {std::string_view("MathFunc023"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc024"), Check::Real, std::string_view("2.718281828459045"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc025"), Check::Real, std::string_view("7.38905609893065"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 2.0
    {std::string_view("MathFunc026"), Check::Real, std::string_view("0.3678794411714423"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0
    {std::string_view("MathFunc027"), Check::Real, std::string_view("148.4131591025766"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 5.0
    {std::string_view("MathFunc028"), Check::Real, std::string_view("22026.46579480672"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 10.0
    {std::string_view("MathFunc029"), Check::Real, std::string_view("2.688117141816136e+43"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 100.0
    {std::string_view("MathFunc030"), Check::Real, std::string_view("10"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1024
    {std::string_view("MathFunc031"), Check::Real, std::string_view("20"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1048576
    {std::string_view("MathFunc032"), Check::Real, std::string_view("30"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1073741824
    {std::string_view("MathFunc033"), Check::Real, std::string_view("31"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 2147483647
    {std::string_view("MathFunc034"), Check::Real, std::string_view("32"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 4294967295
    {std::string_view("MathFunc035"), Check::Real, std::string_view("63"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 9223372036854775807
    {std::string_view("MathFunc036"), Check::Real, std::string_view("23.02585092994046"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e10
    {std::string_view("MathFunc037"), Check::Real, std::string_view("46.05170185988091"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e20
    {std::string_view("MathFunc038"), Check::Real, std::string_view("115.1292546497023"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e50
    {std::string_view("MathFunc039"), Check::Real, std::string_view("230.2585092994046"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e100
    {std::string_view("MathFunc040"), Check::Real, std::string_view("709.1962086421661"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e308
    {std::string_view("MathFunc041"), Check::Real, std::string_view("-690.7755278982137"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e-300
    // {std::string_view("MathFunc042"), Check::Real, std::string_view("nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1e50 -- disabled case
    {std::string_view("MathFunc043"), Check::Real, std::string_view("10"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e10
    {std::string_view("MathFunc044"), Check::Real, std::string_view("50"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e50
    {std::string_view("MathFunc045"), Check::Real, std::string_view("100"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e100
    {std::string_view("MathFunc046"), Check::Real, std::string_view("308"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e308
    {std::string_view("MathFunc047"), Check::Real, std::string_view("200.698970004336"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 5e200
    {std::string_view("MathFunc048"), Check::Real, std::string_view("-300"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e-300
    // {std::string_view("MathFunc049"), Check::Real, std::string_view("nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1e100 -- disabled case
    {std::string_view("MathFunc050"), Check::Real, std::string_view("22026.46579480672"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 10.0
    {std::string_view("MathFunc051"), Check::Real, std::string_view("5.184705528587072e+21"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 50.0
    {std::string_view("MathFunc052"), Check::Real, std::string_view("2.688117141816136e+43"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 100.0
    {std::string_view("MathFunc053"), Check::Real, std::string_view("1.403592217852838e+217"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 500.0
    {std::string_view("MathFunc054"), Check::Real, std::string_view("1.014232054735004e+304"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 700.0
    {std::string_view("MathFunc055"), Check::Real, std::string_view("8.218407461554972e+307"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 709.0
    {std::string_view("MathFunc056"), Check::Real, std::string_view("inf"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 710.0
    {std::string_view("MathFunc057"), Check::Real, std::string_view("9.859676543759771e-305"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -700.0
    {std::string_view("MathFunc058"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc059"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc060"), Check::Real, std::string_view("1.414213562373095"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 2.0
    {std::string_view("MathFunc061"), Check::Real, std::string_view("100000"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e10
    {std::string_view("MathFunc062"), Check::Real, std::string_view("1e+50"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e100
    {std::string_view("MathFunc063"), Check::Real, std::string_view("1e+154"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e308
    // {std::string_view("MathFunc064"), Check::Real, std::string_view("-nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0 -- disabled case
    // {std::string_view("MathFunc065"), Check::Real, std::string_view("-nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1e50 -- disabled case
    {std::string_view("MathFunc074"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc075"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.1
    {std::string_view("MathFunc076"), Check::Real, std::string_view("-2"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.1
    {std::string_view("MathFunc077"), Check::Real, std::string_view("123456"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 123456.789
    {std::string_view("MathFunc078"), Check::Real, std::string_view("-123457"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -123456.789
    {std::string_view("MathFunc079"), Check::Real, std::string_view("1e+20"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e20
    {std::string_view("MathFunc080"), Check::Real, std::string_view("-1e+20"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1e20
    {std::string_view("MathFunc081"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc082"), Check::Real, std::string_view("2"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.1
    {std::string_view("MathFunc083"), Check::Real, std::string_view("-1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.1
    {std::string_view("MathFunc084"), Check::Real, std::string_view("123457"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 123456.001
    {std::string_view("MathFunc085"), Check::Real, std::string_view("-123456"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -123456.001
    {std::string_view("MathFunc086"), Check::Real, std::string_view("1e+20"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e20
    {std::string_view("MathFunc087"), Check::Real, std::string_view("-1e+20"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1e20
    {std::string_view("MathFunc088"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc089"), Check::Real, std::string_view("1.570796326794897"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc090"), Check::Real, std::string_view("-1.570796326794897"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0
    {std::string_view("MathFunc091"), Check::Real, std::string_view("0.5235987755982989"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.5
    {std::string_view("MathFunc092"), Check::Real, std::string_view("-0.5235987755982989"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -0.5
    {std::string_view("MathFunc093"), Check::Real, std::string_view("1e-10"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e-10
    // {std::string_view("MathFunc094"), Check::Real, std::string_view("nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 2.0 -- disabled case
    {std::string_view("MathFunc095"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc096"), Check::Real, std::string_view("3.141592653589793"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0
    {std::string_view("MathFunc097"), Check::Real, std::string_view("1.570796326794897"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc098"), Check::Real, std::string_view("1.047197551196598"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.5
    {std::string_view("MathFunc099"), Check::Real, std::string_view("2.094395102393196"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -0.5
    {std::string_view("MathFunc100"), Check::Real, std::string_view("1.570796326793897"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e-12
    // {std::string_view("MathFunc101"), Check::Real, std::string_view("nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -2.0 -- disabled case
    {std::string_view("MathFunc102"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc103"), Check::Real, std::string_view("0.7853981633974483"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc104"), Check::Real, std::string_view("-0.7853981633974483"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0
    {std::string_view("MathFunc105"), Check::Real, std::string_view("1.570796326694897"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e10
    {std::string_view("MathFunc106"), Check::Real, std::string_view("-1.570796326694897"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1e10
    {std::string_view("MathFunc107"), Check::Real, std::string_view("1e-10"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e-10
    {std::string_view("MathFunc108"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0 RealTypespec 1.0
    {std::string_view("MathFunc109"), Check::Real, std::string_view("1.570796326794897"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0 RealTypespec 0.0
    {std::string_view("MathFunc110"), Check::Real, std::string_view("-1.570796326794897"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0 RealTypespec 0.0
    {std::string_view("MathFunc111"), Check::Real, std::string_view("0.7853981633974483"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0 RealTypespec 1.0
    {std::string_view("MathFunc112"), Check::Real, std::string_view("-2.356194490192345"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0 RealTypespec -1.0
    {std::string_view("MathFunc113"), Check::Real, std::string_view("1.570796326794897"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e308 RealTypespec 1.0
    {std::string_view("MathFunc114"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0 RealTypespec 0.0
    {std::string_view("MathFunc115"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0 RealTypespec 0.0
    {std::string_view("MathFunc116"), Check::Real, std::string_view("5"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 3.0 RealTypespec 4.0
    {std::string_view("MathFunc117"), Check::Real, std::string_view("5"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -3.0 RealTypespec 4.0
    {std::string_view("MathFunc118"), Check::Real, std::string_view("1.414213562373095e+154"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e154 RealTypespec 1e154
    {std::string_view("MathFunc119"), Check::Real, std::string_view("1e+308"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e308 RealTypespec 1.0
    {std::string_view("MathFunc120"), Check::Real, std::string_view("1.414213562373095e+308"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e308 RealTypespec 1e308
    {std::string_view("MathFunc121"), Check::Real, std::string_view("256"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 2.0 RealTypespec 8.0
    {std::string_view("MathFunc122"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 10.0 RealTypespec 0.0
    {std::string_view("MathFunc123"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0 RealTypespec 10.0
    {std::string_view("MathFunc124"), Check::Real, std::string_view("-8"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -2.0 RealTypespec 3.0
    // {std::string_view("MathFunc125"), Check::Real, std::string_view("-nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -2.0 RealTypespec 0.5 -- disabled case
    {std::string_view("MathFunc126"), Check::Real, std::string_view("1e+308"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e154 RealTypespec 2.0
    {std::string_view("MathFunc127"), Check::Real, std::string_view("inf"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e200 RealTypespec 2.0
    {std::string_view("MathFunc128"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc129"), Check::Real, std::string_view("1.175201193643801"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc131"), Check::Real, std::string_view("11013.23287470339"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 10.0
    {std::string_view("MathFunc132"), Check::Real, std::string_view("-11013.23287470339"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -10.0
    {std::string_view("MathFunc133"), Check::Real, std::string_view("5.071160273675022e+303"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 700.0
    // {std::string_view("MathFunc134"), Check::Real, std::string_view("1.116997383080856e+308"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 710.0 -- disabled case
    {std::string_view("MathFunc135"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc136"), Check::Real, std::string_view("1.543080634815244"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc137"), Check::Real, std::string_view("1.543080634815244"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0
    {std::string_view("MathFunc138"), Check::Real, std::string_view("11013.23292010332"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 10.0
    {std::string_view("MathFunc139"), Check::Real, std::string_view("5.071160273675022e+303"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 700.0
    {std::string_view("MathFunc140"), Check::Real, std::string_view("5.071160273675022e+303"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -700.0
    // {std::string_view("MathFunc141"), Check::Real, std::string_view("1.116997383080856e+308"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 710.0 -- disabled case
    {std::string_view("MathFunc142"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc143"), Check::Real, std::string_view("0.7615941559557649"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc144"), Check::Real, std::string_view("-0.7615941559557649"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0
    {std::string_view("MathFunc145"), Check::Real, std::string_view("0.9999999958776927"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 10.0
    {std::string_view("MathFunc146"), Check::Real, std::string_view("-0.9999999958776927"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -10.0
    {std::string_view("MathFunc147"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 700.0
    {std::string_view("MathFunc148"), Check::Real, std::string_view("-1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -700.0
    {std::string_view("MathFunc149"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc150"), Check::Real, std::string_view("0.9999999999999466"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.570796
    {std::string_view("MathFunc151"), Check::Real, std::string_view("-0.9999999999999466"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.570796
    {std::string_view("MathFunc152"), Check::Real, std::string_view("-3.464102066193935e-07"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 3.141593
    {std::string_view("MathFunc153"), Check::Real, std::string_view("-0.4875060250875107"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e10
    {std::string_view("MathFunc154"), Check::Real, std::string_view("0.4875060250875107"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1e10
    {std::string_view("MathFunc155"), Check::Real, std::string_view("1e-10"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e-10
    {std::string_view("MathFunc156"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc157"), Check::Real, std::string_view("0.881373587019543"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc158"), Check::Real, std::string_view("-0.881373587019543"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0
    {std::string_view("MathFunc159"), Check::Real, std::string_view("2.99822295029797"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 10.0
    {std::string_view("MathFunc160"), Check::Real, std::string_view("-2.99822295029797"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -10.0
    {std::string_view("MathFunc161"), Check::Real, std::string_view("46.74484904044086"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e20
    {std::string_view("MathFunc162"), Check::Real, std::string_view("709.889355822726"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e308
    {std::string_view("MathFunc163"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc164"), Check::Real, std::string_view("3.267948965381384e-07"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.570796
    {std::string_view("MathFunc165"), Check::Real, std::string_view("-0.99999999999994"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 3.141593
    {std::string_view("MathFunc166"), Check::Real, std::string_view("-0.99999999999994"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -3.141593
    {std::string_view("MathFunc167"), Check::Real, std::string_view("0.8731196226768561"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e10
    {std::string_view("MathFunc168"), Check::Real, std::string_view("0.8731196226768561"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1e10
    {std::string_view("MathFunc169"), Check::Real, std::string_view("1"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e-10
    {std::string_view("MathFunc170"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc171"), Check::Real, std::string_view("1.316957896924817"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 2.0
    {std::string_view("MathFunc172"), Check::Real, std::string_view("2.993222846126381"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 10.0
    {std::string_view("MathFunc173"), Check::Real, std::string_view("23.7189981105004"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e10
    {std::string_view("MathFunc174"), Check::Real, std::string_view("709.889355822726"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e308
    // {std::string_view("MathFunc175"), Check::Real, std::string_view("-nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.5 -- disabled case
    // {std::string_view("MathFunc176"), Check::Real, std::string_view("-nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -10.0 -- disabled case
    {std::string_view("MathFunc177"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc178"), Check::Real, std::string_view("0.9999996732051568"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.785398
    {std::string_view("MathFunc179"), Check::Real, std::string_view("-0.9999996732051568"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -0.785398
    {std::string_view("MathFunc180"), Check::Real, std::string_view("3060023.306952844"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.570796
    {std::string_view("MathFunc181"), Check::Real, std::string_view("-3060023.306952844"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.570796
    {std::string_view("MathFunc182"), Check::Real, std::string_view("-0.5583496378112418"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e10
    {std::string_view("MathFunc183"), Check::Real, std::string_view("1e-10"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1e-10
    {std::string_view("MathFunc184"), Check::Real, std::string_view("0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.0
    {std::string_view("MathFunc185"), Check::Real, std::string_view("0.5493061443340548"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.5
    {std::string_view("MathFunc186"), Check::Real, std::string_view("-0.5493061443340548"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -0.5
    {std::string_view("MathFunc187"), Check::Real, std::string_view("2.646652412362246"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 0.99
    {std::string_view("MathFunc188"), Check::Real, std::string_view("-2.646652412362246"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -0.99
    {std::string_view("MathFunc189"), Check::Real, std::string_view("inf"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec 1.0
    {std::string_view("MathFunc190"), Check::Real, std::string_view("-inf"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec -1.0
    {std::string_view("MathFunc191"), Check::Real, std::string_view("-5.0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // IntTypespec -5
    {std::string_view("MathFunc192"), Check::Real, std::string_view("5.0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 101
    {std::string_view("MathFunc193"), Check::Real, std::string_view("-10.0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // ByteTypespec -10
    {std::string_view("MathFunc191_2"), Check::Real, std::string_view("101"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // IntTypespec 101
    {std::string_view("MathFunc193_2"), Check::Real, std::string_view("10.0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 1010
    {std::string_view("MathFunc194"), Check::Real, std::string_view("3"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst},  // RealTypespec 3.9
    {std::string_view("MathFunc195"), Check::Real, std::string_view("-3"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst},  // RealTypespec -3.9
    {std::string_view("MathFunc196"), Check::Real, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst},  // RealTypespec 4.7
    {std::string_view("MathFunc197"), Check::Real, std::string_view("16"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst},  // ByteTypespec 16
    {std::string_view("MathFunc198"), Check::Real, std::string_view("255"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst},  // IntTypespec 255
    {std::string_view("MathFunc199"), Check::Real, std::string_view("127"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst},  // IntTypespec 127
    {std::string_view("MathFunc200"), Check::Real, std::string_view("32768"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst},  // IntTypespec 32768
    {std::string_view("MathFunc200_1"), Check::Real, std::string_view("1100"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst},  // LogicTypespec 1100
    {std::string_view("MathFunc201"), Check::Real, std::string_view("4294967295"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // IntTypespec -1
    {std::string_view("MathFunc202"), Check::Real, std::string_view("255"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // IntTypespec 255
    {std::string_view("MathFunc203"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // IntTypespec 0
    {std::string_view("MathFunc203_1"), Check::Real, std::string_view("4294967292"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // IntTypespec -4
    {std::string_view("MathFunc209"), Check::Real, std::string_view("11111111"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst},  // LogicTypespec 11111111
    // {std::string_view("MathFunc204"), Check::Real, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst},  // IntTypespec int RealTypespec 3.9 -- not valid SystemVerilog, see dut.sv
    // {std::string_view("MathFunc205"), Check::Real, std::string_view("10.0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // RealTypespec real IntTypespec 10 -- not valid SystemVerilog, see dut.sv
    // {std::string_view("MathFunc206"), Check::Real, std::string_view("256"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst},  // IntTypespec int LogicTypespec 100000000 -- not valid SystemVerilog, see dut.sv
    // {std::string_view("MathFunc207"), Check::Real, std::string_view("-1"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst},  // IntTypespec int ByteTypespec -1 -- not valid SystemVerilog, see dut.sv
    // {std::string_view("MathFunc208"), Check::Real, std::string_view("3"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst},  // IntTypespec int RealTypespec 3.1 -- not valid SystemVerilog, see dut.sv
    {std::string_view("MathFunc210"), Check::Real, std::string_view("1.0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 0011111111110000000000000000000000000000000000000000000000000000
    {std::string_view("MathFunc211"), Check::Real, std::string_view("2.0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 0100000000000000000000000000000000000000000000000000000000000000
    {std::string_view("MathFunc212"), Check::Real, std::string_view("-1.0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 1011111111110000000000000000000000000000000000000000000000000000
    {std::string_view("MathFunc213"), Check::Real, std::string_view("0.0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 0000000000000000000000000000000000000000000000000000000000000000
    {std::string_view("MathFunc214"), Check::Real, std::string_view("-0.0"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 1000000000000000000000000000000000000000000000000000000000000000
    {std::string_view("MathFunc215"), Check::Real, std::string_view("inf"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 0111111111110000000000000000000000000000000000000000000000000000
    {std::string_view("MathFunc216"), Check::Real, std::string_view("-inf"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 1111111111110000000000000000000000000000000000000000000000000000
    // {std::string_view("MathFunc217"), Check::Real, std::string_view("nan"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 0111111111111000000000000000000000000000000000000000000000000000 -- disabled case
    {std::string_view("MathFunc218"), Check::Real, std::string_view("4.940656e-324"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 0000000000000000000000000000000000000000000000000000000000000001
    {std::string_view("MathFunc219"), Check::Real, std::string_view("4607182418800017408"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst},  // RealTypespec 1.0
    {std::string_view("MathFunc220"), Check::Real, std::string_view("4611686018427387904"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst},  // RealTypespec 2.0
    {std::string_view("MathFunc221"), Check::Real, std::string_view("13830554455654793216"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst},  // RealTypespec -1.0
    {std::string_view("MathFunc222"), Check::Real, std::string_view("0"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst},  // RealTypespec 0.0
    {std::string_view("MathFunc223"), Check::Real, std::string_view("9223372036854775808"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst},  // RealTypespec -0.0
    // {std::string_view("MathFunc224"), Check::Real, std::string_view("9218868437227405312"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst},  // RealTypespec 1.0/0.0 -- disabled case
    // {std::string_view("MathFunc225"), Check::Real, std::string_view("18442240474377011200"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst},  // RealTypespec -1.0/0.0 -- disabled case
    // {std::string_view("MathFunc226"), Check::Real, std::string_view("9221120237041090560"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst},  // RealTypespec 0.0/0.0 -- disabled case
    {std::string_view("MathFunc227"), Check::Real, std::string_view("1.0"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 00111111100000000000000000000000
    {std::string_view("MathFunc228"), Check::Real, std::string_view("2.0"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 01000000000000000000000000000000
    {std::string_view("MathFunc229"), Check::Real, std::string_view("-1.0"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 10111111100000000000000000000000
    {std::string_view("MathFunc230"), Check::Real, std::string_view("0.0"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 00000000000000000000000000000000
    {std::string_view("MathFunc231"), Check::Real, std::string_view("-0.0"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 10000000000000000000000000000000
    {std::string_view("MathFunc232"), Check::Real, std::string_view("inf"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 01111111100000000000000000000000
    {std::string_view("MathFunc233"), Check::Real, std::string_view("-inf"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 11111111100000000000000000000000
    // {std::string_view("MathFunc234"), Check::Real, std::string_view("nan"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 01111111110000000000000000000000 -- disabled case
    {std::string_view("MathFunc235"), Check::Real, std::string_view("1.401298e-45"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst},  // LogicTypespec 00000000000000000000000000000001
    {std::string_view("MathFunc236"), Check::Real, std::string_view("1065353216"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // ShortRealTypespec 1.0
    {std::string_view("MathFunc237"), Check::Real, std::string_view("1073741824"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // ShortRealTypespec 2.0
    {std::string_view("MathFunc238"), Check::Real, std::string_view("3212836864"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // ShortRealTypespec -1.0
    {std::string_view("MathFunc239"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // ShortRealTypespec 0.0
    {std::string_view("MathFunc240"), Check::Real, std::string_view("2147483648"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // ShortRealTypespec -0.0
    // {std::string_view("MathFunc241"), Check::Real, std::string_view("2139095040"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // ShortRealTypespec 1.0/0.0 -- disabled case
    // {std::string_view("MathFunc242"), Check::Real, std::string_view("4286578688"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // ShortRealTypespec -1.0/0.0 -- disabled case
    // {std::string_view("MathFunc243"), Check::Real, std::string_view("2143289344"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst},  // ShortRealTypespec 0.0/0.0 -- disabled case
    // {std::string_view("MathFunc244"), Check::Real, std::string_view("8"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // IntTypespec byte -- disabled case
    // {std::string_view("MathFunc245"), Check::Real, std::string_view("16"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // IntTypespec shortint -- disabled case
    // {std::string_view("MathFunc246"), Check::Real, std::string_view("32"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // IntTypespec int -- disabled case
    // {std::string_view("MathFunc247"), Check::Real, std::string_view("64"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // IntTypespec longint -- disabled case
    // {std::string_view("MathFunc248"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // LogicTypespec logic -- disabled case
    // {std::string_view("MathFunc249"), Check::Real, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // LogicTypespec logic [3:0] -- disabled case
    // {std::string_view("MathFunc250"), Check::Real, std::string_view("8"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // LogicTypespec logic [7:0] -- disabled case
    // {std::string_view("MathFunc251"), Check::Real, std::string_view("16"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // LogicTypespec bit [15:0] -- disabled case
    // {std::string_view("MathFunc252"), Check::Real, std::string_view("64"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // RealTypespec real -- disabled case
    // {std::string_view("MathFunc253"), Check::Real, std::string_view("32"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // RealTypespec shortreal -- disabled case
    // {std::string_view("MathFunc256"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // IntTypespec int -- disabled case
    // {std::string_view("MathFunc257"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // LogicTypespec logic[7:0] -- disabled case
    // {std::string_view("MathFunc258"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // RealTypespec real -- disabled case
    // {std::string_view("MathFunc259"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // IntTypespec string -- disabled case
    // {std::string_view("MathFunc260"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Signed, vpiDecConst},  // IntTypespec $typename(int) -- disabled case
    // {std::string_view("MathFunc270"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0000 LogicTypespec 1 -- disabled case
    // {std::string_view("MathFunc271"), Check::Real, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 1111 LogicTypespec 1 -- disabled case
    // {std::string_view("MathFunc272"), Check::Real, std::string_view("2"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 1010 LogicTypespec 1 -- disabled case
    // {std::string_view("MathFunc273"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 10xz LogicTypespec 1 -- disabled case
    // {std::string_view("MathFunc274"), Check::Real, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // BitTypespec 11001100 LogicTypespec 1 -- disabled case
    // {std::string_view("MathFunc275"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0000 -- disabled case
    // {std::string_view("MathFunc276"), Check::Real, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 1111 -- disabled case
    // {std::string_view("MathFunc277"), Check::Real, std::string_view("3"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 1101 -- disabled case
    // {std::string_view("MathFunc278"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 01xz -- disabled case
    // {std::string_view("MathFunc279"), Check::Real, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // BitTypespec 11110000 -- disabled case
    // {std::string_view("MathFunc280"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0001 -- disabled case
    // {std::string_view("MathFunc281"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0010 -- disabled case
    // {std::string_view("MathFunc282"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0101 -- disabled case
    // {std::string_view("MathFunc283"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0000 -- disabled case
    // {std::string_view("MathFunc284"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // BitTypespec 0001zz00 -- disabled case
    // {std::string_view("MathFunc285"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 00x1 -- disabled case
    // {std::string_view("MathFunc286"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0000 -- disabled case
    // {std::string_view("MathFunc287"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0001 -- disabled case
    // {std::string_view("MathFunc288"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0011 -- disabled case
    // {std::string_view("MathFunc289"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0100 -- disabled case
    // {std::string_view("MathFunc290"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // BitTypespec 00000000 -- disabled case
    // {std::string_view("MathFunc291"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0z00 -- disabled case
    // {std::string_view("MathFunc292"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 0000 -- disabled case
    // {std::string_view("MathFunc293"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 1111 -- disabled case
    // {std::string_view("MathFunc294"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 10x0 -- disabled case
    // {std::string_view("MathFunc295"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 001z -- disabled case
    // {std::string_view("MathFunc296"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec x -- disabled case
    // {std::string_view("MathFunc297"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec 4,294,967,295 -- disabled case
    // {std::string_view("MathFunc300"), Check::Real, std::string_view("8"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec 255 LogicTypespec 1 -- disabled case
    // {std::string_view("MathFunc301"), Check::Real, std::string_view("25"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec -255 LogicTypespec 1 -- disabled case
    // {std::string_view("MathFunc302"), Check::Real, std::string_view("64"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec 18,446,744,073,709,551,615 LogicTypespec 1 -- disabled case
    // {std::string_view("MathFunc303"), Check::Real, std::string_view("63"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec 9,223,372,036,854,775,807 LogicTypespec 1 -- disabled case
    // {std::string_view("MathFunc304"), Check::Real, std::string_view("2"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec -9,223,372,036,854,775,807 LogicTypespec 1 -- disabled case
    // {std::string_view("MathFunc305"), Check::Real, std::string_view("8"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec 255 -- disabled case
    // {std::string_view("MathFunc306"), Check::Real, std::string_view("25"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec -255 -- disabled case
    // {std::string_view("MathFunc307"), Check::Real, std::string_view("64"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec 18,446,744,073,709,551,615 -- disabled case
    // {std::string_view("MathFunc308"), Check::Real, std::string_view("63"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec 9,223,372,036,854,775,807 -- disabled case
    // {std::string_view("MathFunc309"), Check::Real, std::string_view("2"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec -9,223,372,036,854,775,807 -- disabled case
    // {std::string_view("MathFunc310"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec 255 -- disabled case
    // {std::string_view("MathFunc311"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec -255 -- disabled case
    // {std::string_view("MathFunc312"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec 18,446,744,073,709,551,615 -- disabled case
    // {std::string_view("MathFunc313"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec 9,223,372,036,854,775,807 -- disabled case
    // {std::string_view("MathFunc314"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec -9,223,372,036,854,775,807 -- disabled case
    // {std::string_view("MathFunc315"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec 255 -- disabled case
    // {std::string_view("MathFunc316"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec -255 -- disabled case
    // {std::string_view("MathFunc317"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec 18,446,744,073,709,551,615 -- disabled case
    // {std::string_view("MathFunc318"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec 9,223,372,036,854,775,807 -- disabled case
    // {std::string_view("MathFunc319"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec -9,223,372,036,854,775,807 -- disabled case
    // {std::string_view("MathFunc320"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec 255 -- disabled case
    // {std::string_view("MathFunc321"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec -255 -- disabled case
    // {std::string_view("MathFunc322"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec 18,446,744,073,709,551,615 -- disabled case
    // {std::string_view("MathFunc323"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec 9,223,372,036,854,775,807 -- disabled case
    // {std::string_view("MathFunc324"), Check::Real, std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LongIntTypespec -9,223,372,036,854,775,807 -- disabled case
    // {std::string_view("MathFunc325"), Check::Real, std::string_view("2"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 1010 LogicTypespec 1 -- disabled case
    // {std::string_view("MathFunc326"), Check::Real, std::string_view("2"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 1010 LogicTypespec 0 -- disabled case
    // {std::string_view("MathFunc327"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 10x0 LogicTypespec x -- disabled case
    // {std::string_view("MathFunc328"), Check::Real, std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec 10z0 LogicTypespec z -- disabled case
    // {std::string_view("MathFunc329"), Check::Real, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec xxxx LogicTypespec x -- disabled case
    // {std::string_view("MathFunc330"), Check::Real, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // LogicTypespec zzzz LogicTypespec z -- disabled case
    // {std::string_view("MathFunc331"), Check::Real, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // BitTypespec 11001100 BitTypespec 1 -- disabled case
    // {std::string_view("MathFunc331_2"), Check::Real, std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // BitTypespec 11001100 BitTypespec 0 -- disabled case
    // {std::string_view("MathFunc332"), Check::Real, std::string_view("16"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiDecConst},  // IntTypespec 4,294,901760 LogicTypespec 1 -- disabled case
};
// clang-format on

// Resolves names for the evaluator from the parameters and functions of one module.
class ModuleObjectProvider final : public hldb::ObjectProvider {
 public:
  explicit ModuleObjectProvider(const hldb::Module *module) : m_module(module) {}

  const hldb::Any *getObject(std::string_view name, const hldb::Any *, const hldb::Any *, bool) final {
    return hldb::findByName<hldb::Any>(name, m_module->getParameters());
  }
  const hldb::TaskFunc *getTaskFunc(std::string_view name, const hldb::Any *, const hldb::Any *, bool) final {
    return hldb::findByName<hldb::TaskFunc>(name, m_module->getTaskFuncs());
  }
  hldb::Any *getValue(std::string_view name, const hldb::Any *, const hldb::Any *, bool) final {
    return hldb::findByName<hldb::Any>(name, m_module->getParameters());
  }

 private:
  const hldb::Module *const m_module;
};

// The value text read as a real number; 0 when it does not parse.
double toReal(std::string_view text) {
  double value = 0;
  if (!hldb::NumUtils::parseDouble(text, &value)) value = 0;
  return value;
}

}  // namespace

class ExprEvalFuncTest : public Test, public ::testing::WithParamInterface<FunctionCase> {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ExprEvalFunc.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return (m_design == nullptr) ? nullptr : hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  }
};

TEST_P(ExprEvalFuncTest, Reduces) {
  const FunctionCase &c = GetParam();
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(c.m_name, top->getParameters());
  ASSERT_NE(parameter, nullptr) << "localparam '" << c.m_name << "' not found";
  ASSERT_NE(parameter->getExpr(), nullptr) << "localparam '" << c.m_name << "' has no value";

  ModuleObjectProvider provider(top);
  hldb::ExprEval evaluator(&provider, true);

  hldb::Expr *result = nullptr;
  ASSERT_TRUE(evaluator.reduceExpr(parameter->getExpr(), parameter, &result, true))
      << "the value of '" << c.m_name << "' does not reduce to a constant";
  const hldb::Constant *const constant = any_cast<hldb::Constant>(result);
  ASSERT_NE(constant, nullptr) << "the value of '" << c.m_name << "' does not reduce to a constant";

  EXPECT_EQ(constant->getConstType(), c.m_constType);
  switch (c.m_check) {
    case Check::Text: EXPECT_EQ(constant->getDecompile(), c.m_value); break;
    case Check::Real: EXPECT_DOUBLE_EQ(toReal(constant->getDecompile()), toReal(c.m_value)); break;
  }

  if (!c.m_typespec.has_value() && (c.m_sign == Sign::Unchecked)) return;
  const hldb::Typespec *const typespec = hldb::getResolvedTypespec(constant);
  ASSERT_NE(typespec, nullptr) << "the result has no typespec";
  if (c.m_typespec.has_value()) {
    EXPECT_EQ(hldb::AnyTypeName(typespec->getAnyType()), hldb::AnyTypeName(*c.m_typespec));
  }
  if (c.m_sign != Sign::Unchecked) EXPECT_EQ(hldb::getSigned(typespec), c.m_sign == Sign::Signed);
}

INSTANTIATE_TEST_SUITE_P(SystemFunctions, ExprEvalFuncTest, ::testing::ValuesIn(kCases),
                         [](const ::testing::TestParamInfo<FunctionCase> &info) {
                           return std::string(info.param.m_name);
                         });

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
