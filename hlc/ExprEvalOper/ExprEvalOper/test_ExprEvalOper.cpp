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

// Constant evaluation of SystemVerilog operators (IEEE 1800-2023 Clause 11) with hldb::ExprEval, over the
// compiled model of tests/ExprEvalOper/dut.sv.
//
// dut.sv declares one localparam per case. Its value is an operator applied to typed literal operands --
// int'(10), unsigned'(byte'(5)), 4'sb1x0z, shortreal'(1.5), ... -- so each operand carries its own data
// type. Each row of kCases names one localparam; the test reduces the localparam's value
// (Parameter::getExpr()) with hldb::ExprEval and compares the resulting Constant with the row:
//   - the value text,
//   - the kind of its typespec and whether it is signed, where the row gives them,
//   - its const type (vpiBinaryConst, vpiDecConst, ...), where the row gives one.
//
// Increment and decrement (Sec 11.4.2) cannot appear in a constant expression on their own, so those
// localparams call a constant function (Sec 13.4.3) that applies the operator to a local variable; the
// evaluator has to evaluate the function body for them.
//
// TaggedPatternTest_0001 is '{default: 4'b0} for an unpacked array of four 4-bit elements (Sec 10.9.1): its
// row checks that the default pattern expands to four elements of that value.

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/tagged_pattern.h>
#include <hldb/task_func.h>
#include <hldb/typespec.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {
namespace {

enum class Sign { Unchecked, Signed, Unsigned };

enum class Kind {
  Operation,       // reduceExpr() on the localparam's value
  DefaultPattern,  // reduceTaggedPattern() on the default key of the localparam's assignment pattern
};

struct OperatorCase {
  std::string_view m_name;                   // localparam in dut.sv
  std::string_view m_value;                  // expected Constant value
  std::optional<hldb::AnyType> m_typespec;   // expected typespec kind; nullopt: not checked
  Sign m_sign = Sign::Unchecked;             // expected signedness of that typespec
  int32_t m_constType = 0;                   // expected vpiXxxConst; 0: not checked
  std::string_view m_skip;                   // non-empty: the case is skipped with this reason
  Kind m_kind = Kind::Operation;
};

void PrintTo(const OperatorCase &c, std::ostream *os) { *os << c.m_name; }

// clang-format off
const OperatorCase kCases[] = {
    {std::string_view("UnaryTest_0001"), std::string_view("-10"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiMinusOp IntTypespec
    {std::string_view("UnaryTest_0002"), std::string_view("4294967276"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiMinusOp IntTypespec
    {std::string_view("UnaryTest_0003"), std::string_view("4294967295"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiMinusOp IntTypespec
    {std::string_view("UnaryTest_0004"), std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiMinusOp IntTypespec
    {std::string_view("UnaryTest_0005"), std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiMinusOp IntTypespec
    {std::string_view("UnaryTest_0006"), std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiMinusOp IntTypespec
    {std::string_view("UnaryTest_0007"), std::string_view("-30"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiMinusOp LongIntTypespec
    {std::string_view("UnaryTest_0008"), std::string_view("18446744073709551576"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiMinusOp LongIntTypespec
    {std::string_view("UnaryTest_0009"), std::string_view("18446744073709551615"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiMinusOp LongIntTypespec
    {std::string_view("UnaryTest_0010"), std::string_view("18446744073709551361"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiMinusOp LongIntTypespec
    {std::string_view("UnaryTest_0011"), std::string_view("-32767"), hldb::AnyType::ShortIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiMinusOp ShortIntTypespec
    {std::string_view("UnaryTest_0012"), std::string_view("65535"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiMinusOp ShortIntTypespec
    {std::string_view("UnaryTest_0013"), std::string_view("255"), hldb::AnyType::ByteTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiMinusOp ByteTypespec
    {std::string_view("UnaryTest_0014"), std::string_view("-127"), hldb::AnyType::ByteTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiMinusOp ByteTypespec
    {std::string_view("UnaryTest_0015"), std::string_view("10000000000000000000000000000001"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiMinusOp IntegerTypespec
    {std::string_view("UnaryTest_0016"), std::string_view("-3.14159"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiMinusOp RealTypespec
    {std::string_view("UnaryTest_0017"), std::string_view("-0.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiMinusOp ShortRealTypespec
    {std::string_view("UnaryTest_0018"), std::string_view("18446744073709551615"), hldb::AnyType::TimeTypespec, Sign::Unsigned, vpiTimeConst, std::string_view()},  // vpiMinusOp TimeTypespec
    {std::string_view("UnaryTest_0019"), std::string_view("11111111111111111111111111111011"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0020"), std::string_view("00000000000000000000000000000001"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0021"), std::string_view("11110001"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0022"), std::string_view("00000000000000000000000000000001"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0023"), std::string_view("-9223372036854775807"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiMinusOp LongIntTypespec
    {std::string_view("UnaryTest_0024"), std::string_view("10"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPlusOp IntTypespec
    {std::string_view("UnaryTest_0025"), std::string_view("-10"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPlusOp IntTypespec
    {std::string_view("UnaryTest_0026"), std::string_view("20"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPlusOp IntTypespec
    {std::string_view("UnaryTest_0027"), std::string_view("4294967295"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPlusOp IntTypespec
    {std::string_view("UnaryTest_0028"), std::string_view("30"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPlusOp LongIntTypespec
    {std::string_view("UnaryTest_0029"), std::string_view("-30"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPlusOp LongIntTypespec
    {std::string_view("UnaryTest_0030"), std::string_view("40"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPlusOp LongIntTypespec
    {std::string_view("UnaryTest_0031"), std::string_view("18446744073709551615"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPlusOp LongIntTypespec
    {std::string_view("UnaryTest_0032"), std::string_view("32767"), hldb::AnyType::ShortIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPlusOp ShortIntTypespec
    {std::string_view("UnaryTest_0033"), std::string_view("-32767"), hldb::AnyType::ShortIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPlusOp ShortIntTypespec
    {std::string_view("UnaryTest_0034"), std::string_view("65535"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPlusOp ShortIntTypespec
    {std::string_view("UnaryTest_0035"), std::string_view("127"), hldb::AnyType::ByteTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPlusOp ByteTypespec
    {std::string_view("UnaryTest_0036"), std::string_view("-127"), hldb::AnyType::ByteTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPlusOp ByteTypespec
    {std::string_view("UnaryTest_0037"), std::string_view("255"), hldb::AnyType::ByteTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPlusOp ByteTypespec
    {std::string_view("UnaryTest_0038"), std::string_view("01111111111111111111111111111111"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiPlusOp IntegerTypespec
    {std::string_view("UnaryTest_0039"), std::string_view("10000000000000000000000000000001"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiPlusOp IntegerTypespec
    {std::string_view("UnaryTest_0040"), std::string_view("00000101"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0041"), std::string_view("000000011111"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0042"), std::string_view("11111111111111111111111111111111"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0043"), std::string_view("3.14159"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiPlusOp RealTypespec
    {std::string_view("UnaryTest_0044"), std::string_view("-3.14159"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiPlusOp RealTypespec
    {std::string_view("UnaryTest_0045"), std::string_view("0.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiPlusOp ShortRealTypespec
    {std::string_view("UnaryTest_0046"), std::string_view("-0.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiPlusOp ShortRealTypespec
    {std::string_view("UnaryTest_0047"), std::string_view("1"), hldb::AnyType::TimeTypespec, Sign::Unsigned, vpiTimeConst, std::string_view()},  // vpiPlusOp TimeTypespec
    {std::string_view("UnaryTest_0048"), std::string_view("18446744073709551615"), hldb::AnyType::TimeTypespec, Sign::Unsigned, vpiTimeConst, std::string_view()},  // vpiPlusOp TimeTypespec
    {std::string_view("UnaryTest_0049"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiNotOp IntTypespec
    {std::string_view("UnaryTest_0050"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiNotOp IntTypespec
    {std::string_view("UnaryTest_0051"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiNotOp IntTypespec
    {std::string_view("UnaryTest_0052"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiNotOp IntTypespec
    {std::string_view("UnaryTest_0053"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiNotOp LongIntTypespec
    {std::string_view("UnaryTest_0054"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiNotOp LongIntTypespec
    {std::string_view("UnaryTest_0055"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiNotOp LongIntTypespec
    {std::string_view("UnaryTest_0056"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiNotOp LongIntTypespec
    {std::string_view("UnaryTest_0057"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiNotOp ShortIntTypespec
    {std::string_view("UnaryTest_0058"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiNotOp ShortIntTypespec
    {std::string_view("UnaryTest_0059"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiNotOp ByteTypespec
    {std::string_view("UnaryTest_0060"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiNotOp ByteTypespec
    {std::string_view("UnaryTest_0061"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiNotOp IntegerTypespec
    {std::string_view("UnaryTest_0062"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 8-bit value")},  // vpiNotOp IntegerTypespec
    {std::string_view("UnaryTest_0063"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0064"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0065"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0066"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0067"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiNotOp RealTypespec
    {std::string_view("UnaryTest_0068"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiNotOp RealTypespec
    {std::string_view("UnaryTest_0069"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiNotOp RealTypespec
    {std::string_view("UnaryTest_0070"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiNotOp ShortRealTypespec
    {std::string_view("UnaryTest_0071"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiNotOp ShortRealTypespec
    {std::string_view("UnaryTest_0072"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiNotOp ShortRealTypespec
    {std::string_view("UnaryTest_0073"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiTimeConst, std::string_view()},  // vpiNotOp TimeTypespec
    {std::string_view("UnaryTest_0074"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiTimeConst, std::string_view()},  // vpiNotOp TimeTypespec
    {std::string_view("UnaryTest_0075"), std::string_view("-6"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp IntTypespec
    {std::string_view("UnaryTest_0076"), std::string_view("4294967290"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp IntTypespec
    {std::string_view("UnaryTest_0077"), std::string_view("-1"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp IntTypespec
    {std::string_view("UnaryTest_0078"), std::string_view("4294967295"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp IntTypespec
    {std::string_view("UnaryTest_0079"), std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp IntTypespec
    {std::string_view("UnaryTest_0080"), std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp IntTypespec
    {std::string_view("UnaryTest_0081"), std::string_view("-6"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp LongIntTypespec
    {std::string_view("UnaryTest_0082"), std::string_view("18446744073709551610"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp LongIntTypespec
    {std::string_view("UnaryTest_0083"), std::string_view("-1"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp LongIntTypespec
    {std::string_view("UnaryTest_0084"), std::string_view("18446744073709551615"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp LongIntTypespec
    {std::string_view("UnaryTest_0085"), std::string_view("4"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp LongIntTypespec
    {std::string_view("UnaryTest_0086"), std::string_view("4"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp LongIntTypespec
    {std::string_view("UnaryTest_0087"), std::string_view("-6"), hldb::AnyType::ShortIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp ShortIntTypespec
    {std::string_view("UnaryTest_0088"), std::string_view("65530"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp ShortIntTypespec
    {std::string_view("UnaryTest_0089"), std::string_view("4"), hldb::AnyType::ShortIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp ShortIntTypespec
    {std::string_view("UnaryTest_0090"), std::string_view("4"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp ShortIntTypespec
    {std::string_view("UnaryTest_0091"), std::string_view("-1"), hldb::AnyType::ShortIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp ShortIntTypespec
    {std::string_view("UnaryTest_0092"), std::string_view("65535"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp ShortIntTypespec
    {std::string_view("UnaryTest_0093"), std::string_view("-6"), hldb::AnyType::ByteTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp ByteTypespec
    {std::string_view("UnaryTest_0094"), std::string_view("250"), hldb::AnyType::ByteTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp ByteTypespec
    {std::string_view("UnaryTest_0095"), std::string_view("4"), hldb::AnyType::ByteTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp ByteTypespec
    {std::string_view("UnaryTest_0096"), std::string_view("4"), hldb::AnyType::ByteTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp ByteTypespec
    {std::string_view("UnaryTest_0097"), std::string_view("-1"), hldb::AnyType::ByteTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiBitNegOp ByteTypespec
    {std::string_view("UnaryTest_0098"), std::string_view("255"), hldb::AnyType::ByteTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiBitNegOp ByteTypespec
    {std::string_view("UnaryTest_0099"), std::string_view("11111010"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 8-bit value")},  // vpiBitNegOp IntegerTypespec
    {std::string_view("UnaryTest_0102"), std::string_view("00000000000000000000000000000100"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp IntegerTypespec
    {std::string_view("UnaryTest_0103"), std::string_view("11111010"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0104"), std::string_view("00000101"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0106"), std::string_view("00000100"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0108"), std::string_view("18446744073709551610"), hldb::AnyType::TimeTypespec, Sign::Unsigned, vpiTimeConst, std::string_view()},  // vpiBitNegOp TimeTypespec
    {std::string_view("UnaryTest_0110"), std::string_view("4"), hldb::AnyType::TimeTypespec, Sign::Unsigned, vpiTimeConst, std::string_view()},  // vpiBitNegOp TimeTypespec
    {std::string_view("UnaryTest_0111"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryAndOp IntTypespec
    {std::string_view("UnaryTest_0112"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryAndOp IntTypespec
    {std::string_view("UnaryTest_0113"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryAndOp IntTypespec
    {std::string_view("UnaryTest_0114"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryAndOp LongIntTypespec
    {std::string_view("UnaryTest_0115"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryAndOp ShortIntTypespec
    {std::string_view("UnaryTest_0116"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryAndOp ByteTypespec
    {std::string_view("UnaryTest_0117"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryOrOp IntTypespec
    {std::string_view("UnaryTest_0118"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryOrOp IntTypespec
    {std::string_view("UnaryTest_0119"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryOrOp IntTypespec
    {std::string_view("UnaryTest_0120"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0121"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0122"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryNandOp IntTypespec
    {std::string_view("UnaryTest_0123"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryNandOp IntTypespec
    {std::string_view("UnaryTest_0124"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryNandOp ShortIntTypespec
    {std::string_view("UnaryTest_0125"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryNorOp IntTypespec
    {std::string_view("UnaryTest_0126"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryNorOp IntTypespec
    {std::string_view("UnaryTest_0127"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0128"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryXorOp IntTypespec
    {std::string_view("UnaryTest_0129"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryXorOp IntTypespec
    {std::string_view("UnaryTest_0130"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryXorOp IntTypespec
    {std::string_view("UnaryTest_0131"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryXorOp ShortIntTypespec
    {std::string_view("UnaryTest_0132"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryXNorOp IntTypespec
    {std::string_view("UnaryTest_0133"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryXNorOp IntTypespec
    {std::string_view("UnaryTest_0134"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiUnaryXNorOp ShortIntTypespec
    {std::string_view("UnaryTest_0135"), std::string_view("11"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPreIncOp IntTypespec
    {std::string_view("UnaryTest_0136"), std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPreIncOp IntTypespec
    {std::string_view("UnaryTest_0137"), std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPreIncOp IntTypespec
    {std::string_view("UnaryTest_0138"), std::string_view("9223372036854775807"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPreIncOp LongIntTypespec
    {std::string_view("UnaryTest_0139"), std::string_view("0"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPreIncOp LongIntTypespec
    {std::string_view("UnaryTest_0140"), std::string_view("0"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPreIncOp LongIntTypespec
    {std::string_view("UnaryTest_0141"), std::string_view("9"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPreDecOp IntTypespec
    {std::string_view("UnaryTest_0142"), std::string_view("-1"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPreDecOp IntTypespec
    {std::string_view("UnaryTest_0143"), std::string_view("4294967295"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPreDecOp IntTypespec
    {std::string_view("UnaryTest_0144"), std::string_view("-1"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPreDecOp LongIntTypespec
    {std::string_view("UnaryTest_0145"), std::string_view("9223372036854775807"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPreDecOp LongIntTypespec
    {std::string_view("UnaryTest_0146"), std::string_view("18446744073709551615"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPreDecOp LongIntTypespec
    {std::string_view("UnaryTest_0147"), std::string_view("5"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPostIncOp IntTypespec
    {std::string_view("UnaryTest_0148"), std::string_view("-1"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPostIncOp IntTypespec
    {std::string_view("UnaryTest_0149"), std::string_view("4294967295"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPostIncOp IntTypespec
    {std::string_view("UnaryTest_0150"), std::string_view("-1"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPostIncOp LongIntTypespec
    {std::string_view("UnaryTest_0151"), std::string_view("18446744073709551615"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPostIncOp LongIntTypespec
    {std::string_view("UnaryTest_0152"), std::string_view("5"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPostDecOp IntTypespec
    {std::string_view("UnaryTest_0153"), std::string_view("-1"), hldb::AnyType::IntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPostDecOp IntTypespec
    {std::string_view("UnaryTest_0154"), std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPostDecOp IntTypespec
    {std::string_view("UnaryTest_0155"), std::string_view("-5"), hldb::AnyType::LongIntTypespec, Sign::Signed, vpiIntConst, std::string_view()},  // vpiPostDecOp LongIntTypespec
    {std::string_view("UnaryTest_0156"), std::string_view("0"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, vpiIntConst, std::string_view()},  // vpiPostDecOp LongIntTypespec
    {std::string_view("UnaryTest_0163"), std::string_view("1.5"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiPreIncOp RealTypespec
    {std::string_view("UnaryTest_0164"), std::string_view("0.5"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiPreIncOp RealTypespec
    {std::string_view("UnaryTest_0165"), std::string_view("-0.5"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiPreDecOp RealTypespec
    {std::string_view("UnaryTest_0166"), std::string_view("-1.5"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiPreDecOp RealTypespec
    {std::string_view("UnaryTest_0167"), std::string_view("xxxx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0168"), std::string_view("xxxx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0169"), std::string_view("xxxx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0170"), std::string_view("xxxx"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiMinusOp IntegerTypespec
    {std::string_view("UnaryTest_0171"), std::string_view("xxxx"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiMinusOp IntegerTypespec
    {std::string_view("UnaryTest_0172"), std::string_view("xxxx"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiMinusOp IntegerTypespec
    {std::string_view("UnaryTest_0173"), std::string_view("x1z0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0174"), std::string_view("zzzz"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0175"), std::string_view("xx11"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0176"), std::string_view("zx01"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiPlusOp IntegerTypespec
    {std::string_view("UnaryTest_0178"), std::string_view("000z"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiPlusOp IntegerTypespec
    {std::string_view("UnaryTest_0179"), std::string_view("111x"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiPlusOp IntegerTypespec
    {std::string_view("UnaryTest_0180"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0181"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0182"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0183"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiNotOp IntegerTypespec
    {std::string_view("UnaryTest_0184"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiNotOp IntegerTypespec
    {std::string_view("UnaryTest_0185"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiNotOp IntegerTypespec
    {std::string_view("UnaryTest_0186"), std::string_view("0x1x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0187"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0188"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0189"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0184_2"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0185_2"), std::string_view("xxxx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0186_2"), std::string_view("zxzx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0187_2"), std::string_view("xxxx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0188_2"), std::string_view("zzz1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0189_2"), std::string_view("x111"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0190"), std::string_view("000x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0191"), std::string_view("000x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0192"), std::string_view("111x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0193"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0194"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0195"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0196"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0197"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0198"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0199"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0200"), std::string_view("x111"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiBitNegOp IntegerTypespec
    {std::string_view("UnaryTest_0201"), std::string_view("000x"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiBitNegOp IntegerTypespec
    {std::string_view("UnaryTest_0202"), std::string_view("000x"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiBitNegOp IntegerTypespec
    {std::string_view("UnaryTest_0203"), std::string_view("111x"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiBitNegOp IntegerTypespec
    {std::string_view("UnaryTest_0204"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryAndOp IntegerTypespec
    {std::string_view("UnaryTest_0205"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryAndOp IntegerTypespec
    {std::string_view("UnaryTest_0206"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryAndOp IntegerTypespec
    {std::string_view("UnaryTest_0207"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryAndOp IntegerTypespec
    {std::string_view("UnaryTest_0208"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryOrOp IntegerTypespec
    {std::string_view("UnaryTest_0209"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryOrOp IntegerTypespec
    {std::string_view("UnaryTest_0210"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryOrOp IntegerTypespec
    {std::string_view("UnaryTest_0211"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryOrOp IntegerTypespec
    {std::string_view("UnaryTest_0212"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryXorOp IntegerTypespec
    {std::string_view("UnaryTest_0213"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryXorOp IntegerTypespec
    {std::string_view("UnaryTest_0214"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryXorOp IntegerTypespec
    {std::string_view("UnaryTest_0215"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryXorOp IntegerTypespec
    {std::string_view("UnaryTest_0216"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryNandOp IntegerTypespec
    {std::string_view("UnaryTest_0217"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryNorOp IntegerTypespec
    {std::string_view("UnaryTest_0218"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryXNorOp IntegerTypespec
    {std::string_view("UnaryTest_0219"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiUnaryNandOp IntegerTypespec
    {std::string_view("UnaryTest_0220"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0221"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0222"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0223"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0224"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0225"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0226"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0227"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0228"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0229"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0230"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0231"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0232"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0233"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0234"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0235"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0236"), std::string_view("11"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0237"), std::string_view("10"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0238"), std::string_view("01"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0239"), std::string_view("00"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0240"), std::string_view("1x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0241"), std::string_view("1x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0242"), std::string_view("0x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0243"), std::string_view("0x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0244"), std::string_view("x1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0245"), std::string_view("x0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0246"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0247"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0248"), std::string_view("x1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0249"), std::string_view("x0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0250"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0251"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0252"), std::string_view("00"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0253"), std::string_view("01"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0254"), std::string_view("10"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0255"), std::string_view("11"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0256"), std::string_view("0x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0257"), std::string_view("0z"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0258"), std::string_view("1x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0259"), std::string_view("1z"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0260"), std::string_view("x0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0261"), std::string_view("x1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0262"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0263"), std::string_view("xz"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0264"), std::string_view("z0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0265"), std::string_view("z1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0266"), std::string_view("zx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0267"), std::string_view("zz"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0268"), std::string_view("00"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0269"), std::string_view("11"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0270"), std::string_view("10"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0271"), std::string_view("01"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0272"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0273"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0274"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0275"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0276"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0277"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0278"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0279"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0280"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0281"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0282"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0283"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0284"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0285"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0286"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0287"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0288"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0289"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0290"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0291"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0292"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0293"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0294"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0295"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0296"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0297"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0298"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0299"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0300"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0301"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0302"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0303"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0304"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0305"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0306"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0307"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0308"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0309"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0310"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0311"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0312"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0313"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0314"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0315"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0316"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0317"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0318"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0319"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0320"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0321"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0322"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0323"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0324"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0325"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0326"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0327"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0328"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0329"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0330"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0331"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0332"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0333"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0334"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0335"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0336"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0337"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0338"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0339"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0340"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0341"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0342"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0343"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0344"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0345"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0346"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0347"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0348"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0349"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0350"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0351"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0352"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0353"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0354"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0355"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0356"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0357"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0358"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0359"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0360"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0361"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0362"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0363"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0364"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0365"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0366"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0367"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0368"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0369"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0370"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0371"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0372"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0373"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0374"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0375"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0376"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0377"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0378"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0379"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0380"), std::string_view("01"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0381"), std::string_view("10"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0382"), std::string_view("11"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0383"), std::string_view("00"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0384"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0385"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0386"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0387"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0388"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0389"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0390"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0391"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0392"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0393"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0394"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0395"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0396"), std::string_view("00"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0397"), std::string_view("01"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0398"), std::string_view("10"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0399"), std::string_view("11"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0400"), std::string_view("0x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0401"), std::string_view("0z"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0402"), std::string_view("1x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0403"), std::string_view("1z"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0404"), std::string_view("x0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0405"), std::string_view("x1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0406"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0407"), std::string_view("xz"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0408"), std::string_view("z0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0409"), std::string_view("z1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0410"), std::string_view("zx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0411"), std::string_view("zz"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0412"), std::string_view("11"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0413"), std::string_view("00"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0414"), std::string_view("01"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0415"), std::string_view("10"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0416"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0417"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0418"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0419"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0420"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0421"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0422"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0423"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0424"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0425"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0426"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0427"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0428"), std::string_view("00"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0429"), std::string_view("01"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0430"), std::string_view("10"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0431"), std::string_view("11"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0432"), std::string_view("0x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0433"), std::string_view("0z"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0434"), std::string_view("1x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0435"), std::string_view("1z"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0436"), std::string_view("x0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0437"), std::string_view("x1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0438"), std::string_view("xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0439"), std::string_view("xz"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0440"), std::string_view("z0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0441"), std::string_view("z1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0442"), std::string_view("zx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0443"), std::string_view("zz"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0444"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0445"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0446"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0447"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNotOp LogicTypespec
    {std::string_view("UnaryTest_0448"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0449"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0450"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0451"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitNegOp LogicTypespec
    {std::string_view("UnaryTest_0452"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0453"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0454"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0455"), std::string_view("z"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPlusOp LogicTypespec
    {std::string_view("UnaryTest_0456"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0457"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0458"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0459"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMinusOp LogicTypespec
    {std::string_view("UnaryTest_0460"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0461"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0462"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0463"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryAndOp LogicTypespec
    {std::string_view("UnaryTest_0464"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0465"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0466"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0467"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNandOp LogicTypespec
    {std::string_view("UnaryTest_0468"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0469"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0470"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0471"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryOrOp LogicTypespec
    {std::string_view("UnaryTest_0472"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0473"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0474"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0475"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryNorOp LogicTypespec
    {std::string_view("UnaryTest_0476"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0477"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0478"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0479"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXorOp LogicTypespec
    {std::string_view("UnaryTest_0480"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0481"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0482"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0483"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiUnaryXNorOp LogicTypespec
    {std::string_view("UnaryTest_0484"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0485"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0486"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0487"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreIncOp LogicTypespec
    {std::string_view("UnaryTest_0488"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0489"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0490"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0491"), std::string_view("z"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostIncOp LogicTypespec
    {std::string_view("UnaryTest_0492"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0493"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0494"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0495"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPreDecOp LogicTypespec
    {std::string_view("UnaryTest_0496"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0497"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0498"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("UnaryTest_0499"), std::string_view("z"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiPostDecOp LogicTypespec
    {std::string_view("PromotionTest_0001"), std::string_view("246913578"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec IntTypespec
    {std::string_view("PromotionTest_0002"), std::string_view("9876666666912"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec LongIntTypespec
    {std::string_view("PromotionTest_0003"), std::string_view("123469134"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec ShortIntTypespec
    {std::string_view("PromotionTest_0004"), std::string_view("123469134.1"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec RealTypespec
    {std::string_view("PromotionTest_0005"), std::string_view("123457.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec ShortRealTypespec
    {std::string_view("PromotionTest_0006"), std::string_view("00000111010110111100110100010110"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec LogicTypespec
    {std::string_view("PromotionTest_0007"), std::string_view("00000000000000000000000000000010"), hldb::AnyType::IntegerTypespec, Sign::Signed, 0, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp IntTypespec IntegerTypespec
    {std::string_view("PromotionTest_0008"), std::string_view("123456889"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec ByteTypespec
    {std::string_view("PromotionTest_0009"), std::string_view("9876666666912"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp LongIntTypespec IntTypespec
    {std::string_view("PromotionTest_0010"), std::string_view("19753086420246"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp LongIntTypespec LongIntTypespec
    {std::string_view("PromotionTest_0011"), std::string_view("9876543222468"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp LongIntTypespec ShortIntTypespec
    {std::string_view("PromotionTest_0012"), std::string_view("9876543222468"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp LongIntTypespec RealTypespec
    {std::string_view("PromotionTest_0013"), std::string_view("987655.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp LongIntTypespec ShortRealTypespec
    {std::string_view("PromotionTest_0014"), std::string_view("0000000000000000000010001111101110001111110110011000001010001100"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp LongIntTypespec LogicTypespec
    {std::string_view("PromotionTest_0015"), std::string_view("0000000000000000000000000000000000000000000000000000000000001011"), hldb::AnyType::IntegerTypespec, Sign::Signed, 0, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp LongIntTypespec IntegerTypespec
    {std::string_view("PromotionTest_0016"), std::string_view("9876543210223"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp LongIntTypespec ByteTypespec
    {std::string_view("PromotionTest_0017"), std::string_view("123469134"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortIntTypespec IntTypespec
    {std::string_view("PromotionTest_0018"), std::string_view("9876543222468"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortIntTypespec LongIntTypespec
    {std::string_view("PromotionTest_0019"), std::string_view("24690"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortIntTypespec ShortIntTypespec
    {std::string_view("PromotionTest_0020"), std::string_view("24690"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortIntTypespec RealTypespec
    {std::string_view("PromotionTest_0021"), std::string_view("2.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortIntTypespec ShortRealTypespec
    {std::string_view("PromotionTest_0022"), std::string_view("0000000000000010"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortIntTypespec LogicTypespec
    {std::string_view("PromotionTest_0023"), std::string_view("0000000000000010"), hldb::AnyType::IntegerTypespec, Sign::Signed, 0, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp ShortIntTypespec IntegerTypespec
    {std::string_view("PromotionTest_0024"), std::string_view("12445"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortIntTypespec ByteTypespec
    {std::string_view("PromotionTest_0025"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp RealTypespec IntTypespec
    {std::string_view("PromotionTest_0026"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp RealTypespec LongIntTypespec
    {std::string_view("PromotionTest_0027"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp RealTypespec ShortIntTypespec
    {std::string_view("PromotionTest_0028"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp RealTypespec RealTypespec
    {std::string_view("PromotionTest_0029"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp RealTypespec ShortRealTypespec
    {std::string_view("PromotionTest_0030"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp RealTypespec LogicTypespec
    {std::string_view("PromotionTest_0031"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp RealTypespec IntegerTypespec
    {std::string_view("PromotionTest_0032"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp RealTypespec ByteTypespec
    {std::string_view("PromotionTest_0033"), std::string_view("2.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortRealTypespec IntTypespec
    {std::string_view("PromotionTest_0034"), std::string_view("2.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortRealTypespec LongIntTypespec
    {std::string_view("PromotionTest_0035"), std::string_view("2.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortRealTypespec ShortIntTypespec
    {std::string_view("PromotionTest_0036"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortRealTypespec RealTypespec
    {std::string_view("PromotionTest_0037"), std::string_view("2.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortRealTypespec ShortRealTypespec
    {std::string_view("PromotionTest_0038"), std::string_view("2.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortRealTypespec LogicTypespec
    {std::string_view("PromotionTest_0039"), std::string_view("2.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp ShortRealTypespec IntegerTypespec
    {std::string_view("PromotionTest_0040"), std::string_view("2.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortRealTypespec ByteTypespec
    {std::string_view("PromotionTest_0041"), std::string_view("00000000000000000000000000000010"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec IntTypespec
    {std::string_view("PromotionTest_0042"), std::string_view("0000000000000000000000000000000000000000000000000000000000000010"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LongIntTypespec
    {std::string_view("PromotionTest_0043"), std::string_view("0000000000000010"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec ShortIntTypespec
    {std::string_view("PromotionTest_0044"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiAddOp LogicTypespec RealTypespec
    {std::string_view("PromotionTest_0045"), std::string_view("2.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst, std::string_view()},  // vpiAddOp LogicTypespec ShortRealTypespec
    {std::string_view("PromotionTest_0046"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("PromotionTest_0047"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp LogicTypespec IntegerTypespec
    {std::string_view("PromotionTest_0048"), std::string_view("00000010"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec ByteTypespec
    {std::string_view("PromotionTest_0049"), std::string_view("00000000000000000000000000000010"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp IntegerTypespec IntTypespec
    {std::string_view("PromotionTest_0050"), std::string_view("0000000000000000000000000000000000000000000000000000000000000010"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp IntegerTypespec LongIntTypespec
    {std::string_view("PromotionTest_0051"), std::string_view("0000000000000010"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp IntegerTypespec ShortIntTypespec
    {std::string_view("PromotionTest_0052"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, vpiRealConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp IntegerTypespec RealTypespec
    {std::string_view("PromotionTest_0053"), std::string_view("2.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, vpiRealConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp IntegerTypespec ShortRealTypespec
    {std::string_view("PromotionTest_0054"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp IntegerTypespec LogicTypespec
    {std::string_view("PromotionTest_0055"), std::string_view("0"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp IntegerTypespec IntegerTypespec
    {std::string_view("PromotionTest_0056"), std::string_view("00000010"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp IntegerTypespec ByteTypespec
    {std::string_view("PromotionTest_0057"), std::string_view("123456889"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ByteTypespec IntTypespec
    {std::string_view("PromotionTest_0058"), std::string_view("9876543210223"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ByteTypespec LongIntTypespec
    {std::string_view("PromotionTest_0059"), std::string_view("12445"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ByteTypespec ShortIntTypespec
    {std::string_view("PromotionTest_0060"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ByteTypespec RealTypespec
    {std::string_view("PromotionTest_0061"), std::string_view("2.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ByteTypespec ShortRealTypespec
    {std::string_view("PromotionTest_0062"), std::string_view("00000010"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ByteTypespec LogicTypespec
    {std::string_view("PromotionTest_0063"), std::string_view("00000010"), hldb::AnyType::IntegerTypespec, Sign::Signed, 0, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiAddOp ByteTypespec IntegerTypespec
    {std::string_view("PromotionTest_0064"), std::string_view("2"), hldb::AnyType::ByteTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0001"), std::string_view("30"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0002"), std::string_view("30"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiAddOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0003"), std::string_view("30"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0004"), std::string_view("-10"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0005"), std::string_view("25"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0006"), std::string_view("-2"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0007"), std::string_view("2147483648"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0008"), std::string_view("4294967296"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiAddOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0009"), std::string_view("150"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0010"), std::string_view("12"), hldb::AnyType::ByteTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0012"), std::string_view("5.140000000000001"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp RealTypespec RealTypespec
    {std::string_view("BinaryTest_0013"), std::string_view("-0.75"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortRealTypespec ShortRealTypespec
    {std::string_view("BinaryTest_0014"), std::string_view("100101100"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 8-bit value")},  // vpiAddOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0015"), std::string_view("150"), hldb::AnyType::TimeTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiAddOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0016"), std::string_view("10"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiSubOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0017"), std::string_view("20"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiSubOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0018"), std::string_view("-30"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiSubOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0019"), std::string_view("-25"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiSubOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0020"), std::string_view("8"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiSubOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0021"), std::string_view("2147483646"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiSubOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0022"), std::string_view("4294967294"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiSubOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0023"), std::string_view("50"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiSubOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0024"), std::string_view("5"), hldb::AnyType::ByteTypespec, Sign::Signed, 0, std::string_view()},  // vpiSubOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0026"), std::string_view("3.14"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiSubOp RealTypespec RealTypespec
    {std::string_view("BinaryTest_0027"), std::string_view("-2.25"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiSubOp ShortRealTypespec ShortRealTypespec
    {std::string_view("BinaryTest_0028"), std::string_view("01100100"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 8-bit value")},  // vpiSubOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0029"), std::string_view("750"), hldb::AnyType::TimeTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiSubOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0030"), std::string_view("2"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiDivOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0031"), std::string_view("8"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiDivOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0032"), std::string_view("-3"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiDivOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0033"), std::string_view("10"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiDivOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0034"), std::string_view("214748364"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiDivOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0035"), std::string_view("1431655765"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiDivOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0036"), std::string_view("25"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiDivOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0037"), std::string_view("4"), hldb::AnyType::ByteTypespec, Sign::Signed, 0, std::string_view()},  // vpiDivOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0039"), std::string_view("2.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiDivOp RealTypespec RealTypespec
    {std::string_view("BinaryTest_0040"), std::string_view("-1.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiDivOp ShortRealTypespec ShortRealTypespec
    {std::string_view("BinaryTest_0041"), std::string_view("00000010"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 8-bit value")},  // vpiDivOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0042"), std::string_view("20"), hldb::AnyType::TimeTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiDivOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0051"), std::string_view("20"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiMultOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0052"), std::string_view("21"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiMultOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0053"), std::string_view("-60"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiMultOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0054"), std::string_view("32"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiMultOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0055"), std::string_view("6000000000"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiMultOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0056"), std::string_view("1000"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiMultOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0057"), std::string_view("48"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiMultOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0058"), std::string_view("0"), hldb::AnyType::ByteTypespec, Sign::Signed, 0, std::string_view()},  // vpiMultOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0060"), std::string_view("7.5"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiMultOp RealTypespec RealTypespec
    {std::string_view("BinaryTest_0061"), std::string_view("-3"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiMultOp ShortRealTypespec ShortRealTypespec
    {std::string_view("BinaryTest_0062"), std::string_view("500"), hldb::AnyType::TimeTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiMultOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0063"), std::string_view("2"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiModOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0064"), std::string_view("4"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiModOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0065"), std::string_view("-3"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiModOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0066"), std::string_view("-3"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiModOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0067"), std::string_view("295"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiModOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0070"), std::string_view("00000001"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 8-bit value")},  // vpiModOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0071"), std::string_view("5"), hldb::AnyType::TimeTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiModOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0075"), std::string_view("256"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiPowerOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0076"), std::string_view("-8"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiPowerOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0077"), std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiPowerOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0078"), std::string_view("1000000"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiPowerOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0080"), std::string_view("16"), hldb::AnyType::RealTypespec, Sign::Signed, 0, std::string_view()},  // vpiPowerOp RealTypespec RealTypespec
    {std::string_view("BinaryTest_0081"), std::string_view("1011011001"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 10-bit value")},  // vpiPowerOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0082"), std::string_view("100"), hldb::AnyType::TimeTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiPowerOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0084"), std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiPowerOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0085"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiEqOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0086"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiEqOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0087"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiEqOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0088"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiEqOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0089"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 10-bit value")},  // vpiEqOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0091"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiEqOp RealTypespec RealTypespec
    {std::string_view("BinaryTest_0092"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiEqOp ShortRealTypespec ShortRealTypespec
    {std::string_view("BinaryTest_0095"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiEqOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0100"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiNeqOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0101"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiNeqOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0102"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiNeqOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0103"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiNeqOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0104"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiNeqOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0105"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiNeqOp RealTypespec RealTypespec
    {std::string_view("BinaryTest_0107"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiNeqOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0112"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiGtOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0113"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiGtOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0114"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiGtOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0116"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiGtOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0117"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiGtOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0118"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiGtOp ShortRealTypespec ShortRealTypespec
    {std::string_view("BinaryTest_0119"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLtOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0120"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLtOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0121"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLtOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0123"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLtOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0124"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLtOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0125"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLtOp ShortRealTypespec ShortRealTypespec
    {std::string_view("BinaryTest_0126"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiGeOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0127"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiGeOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0128"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiGeOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0130"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLeOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0131"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLeOp ShortRealTypespec ShortRealTypespec
    {std::string_view("BinaryTest_0132"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLeOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0133"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLeOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0134"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLeOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0136"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogAndOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0137"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogAndOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0138"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogAndOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0139"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogAndOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0140"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogAndOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0141"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiLogAndOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0142"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogAndOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0143"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLogAndOp RealTypespec RealTypespec
    {std::string_view("BinaryTest_0144"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLogAndOp ShortRealTypespec ShortRealTypespec
    {std::string_view("BinaryTest_0149"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogOrOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0150"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogOrOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0151"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogOrOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0152"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogOrOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0153"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogOrOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0154"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiLogOrOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0155"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogOrOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0156"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLogOrOp RealTypespec RealTypespec
    {std::string_view("BinaryTest_0157"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, 0, std::string_view()},  // vpiLogOrOp ShortRealTypespec ShortRealTypespec
    {std::string_view("BinaryTest_0162"), std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitAndOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0163"), std::string_view("7"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitAndOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0164"), std::string_view("0"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitAndOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0165"), std::string_view("1"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitAndOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0166"), std::string_view("0000"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiBitAndOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0167"), std::string_view("2"), hldb::AnyType::TimeTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitAndOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0174"), std::string_view("7"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitOrOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0175"), std::string_view("9"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitOrOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0176"), std::string_view("3"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitOrOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0177"), std::string_view("129"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitOrOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0178"), std::string_view("0110"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiBitOrOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0179"), std::string_view("11"), hldb::AnyType::TimeTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitOrOp TimeTypespec TimeTypespec
    {std::string_view("BinaryTest_0185"), std::string_view("6"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitXorOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0186"), std::string_view("6"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitXorOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0187"), std::string_view("4"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitXorOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0188"), std::string_view("254"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitXorOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0189"), std::string_view("1100"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiBitXorOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0194"), std::string_view("4294967289"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitXnorOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0195"), std::string_view("18446744073709551609"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitXnorOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0196"), std::string_view("65531"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitXnorOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0197"), std::string_view("1"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitXnorOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0198"), std::string_view("0011"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiBitXnorOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0204"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogAndOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0205"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 8-bit value")},  // vpiLogAndOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0206"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogOrOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0207"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLogOrOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0208"), std::string_view("4294967289"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitAndOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0212"), std::string_view("7"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitXorOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0213"), std::string_view("0"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitXorOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0214"), std::string_view("4294967295"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiBitXnorOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0210"), std::string_view("11111111111111111111111111111110"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0215"), std::string_view("11111111111111111111111111111100"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXnorOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0216"), std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0217"), std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0218"), std::string_view("4294967294"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0219"), std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0220"), std::string_view("1073741820"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiRShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0221"), std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiRShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0222"), std::string_view("-16"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiArithLShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0223"), std::string_view("-1"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiArithRShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0224"), std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0226"), std::string_view("0"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiRShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0227"), std::string_view("0100"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0228"), std::string_view("001x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiRShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0228_2"), std::string_view("4294967294"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0229"), std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Signed, 0, std::string_view()},  // vpiRShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0230"), std::string_view("1"), hldb::AnyType::IntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0231"), std::string_view("0"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiLShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0232"), std::string_view("0"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiLShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0233"), std::string_view("11111111111111111111111111111000"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 2-bit value")},  // vpiLShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0234"), std::string_view("00000000001111111111111111110000"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 4-bit value")},  // vpiRShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0235"), std::string_view("00000000001"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 11-bit value")},  // vpiRShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0236"), std::string_view("11111111111111111111111111100000"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 3-bit value")},  // vpiArithLShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0237"), std::string_view("00000000000000001111111111111111"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 5-bit value")},  // vpiArithRShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0238"), std::string_view("0"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiLShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0239"), std::string_view("0000000000000000000000000000000000000000000000000000000000000001"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 64-bit value")},  // vpiRShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0240"), std::string_view("00000000"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 8-bit value")},  // vpiLShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0243"), std::string_view("01000000000000000000000000000000"), hldb::AnyType::IntegerTypespec, Sign::Signed, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiArithRShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0244"), std::string_view("0"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 1-bit value")},  // vpiLShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0281"), std::string_view("10010000"), hldb::AnyType::IntegerTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view("expected value not yet recomputed: integer is 32 bits (Sec 6.11), this operand was a 8-bit value")},  // vpiLShiftOp IntegerTypespec IntegerTypespec
    {std::string_view("BinaryTest_0245"), std::string_view("2"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0245_2"), std::string_view("2"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0246"), std::string_view("-4"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiLShiftOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0247"), std::string_view("9223372036854775808"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0248"), std::string_view("1"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiRShiftOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0249"), std::string_view("1"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiRShiftOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0250"), std::string_view("-32"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiArithLShiftOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0251"), std::string_view("-1"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiArithRShiftOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0253"), std::string_view("65280"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0256"), std::string_view("0"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0257"), std::string_view("1"), hldb::AnyType::LongIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiRShiftOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0258"), std::string_view("-2"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiLShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0259"), std::string_view("30"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiLShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0260"), std::string_view("16384"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiRShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0261"), std::string_view("15"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiRShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0262"), std::string_view("-512"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiArithLShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0263"), std::string_view("-16"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiArithRShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0264"), std::string_view("40"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0265"), std::string_view("240"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0267"), std::string_view("0"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0268"), std::string_view("-1"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiArithRShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0269"), std::string_view("15"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiRShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0271"), std::string_view("16"), hldb::AnyType::ShortIntTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiArithLShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0272"), std::string_view("16380"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiRShiftOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0273"), std::string_view("2"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0274"), std::string_view("254"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0275"), std::string_view("1"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiRShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0276"), std::string_view("-1"), hldb::AnyType::ByteTypespec, Sign::Signed, 0, std::string_view()},  // vpiArithRShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0277"), std::string_view("32"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiArithLShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0278"), std::string_view("0"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0280"), std::string_view("240"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0282"), std::string_view("-1"), hldb::AnyType::ByteTypespec, Sign::Signed, 0, std::string_view()},  // vpiRShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0283"), std::string_view("-1"), hldb::AnyType::ByteTypespec, Sign::Signed, 0, std::string_view()},  // vpiArithRShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0284"), std::string_view("16"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiArithLShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0285"), std::string_view("0"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiLShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0286"), std::string_view("0"), hldb::AnyType::ByteTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiRShiftOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0011"), std::string_view("100000000"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0025"), std::string_view("011111111"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0038"), std::string_view("01000"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiDivOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0059"), std::string_view("1100"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0068"), std::string_view("00000101"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiModOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0079"), std::string_view("10000"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiPowerOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0093"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0094"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0096"), std::string_view("X"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0097"), std::string_view("X"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0098"), std::string_view("X"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0099"), std::string_view("X"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0106"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0108"), std::string_view("X"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0109"), std::string_view("X"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0110"), std::string_view("X"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0111"), std::string_view("X"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0115"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0122"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0129"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0135"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0145"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0146"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0158"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0159"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0168"), std::string_view("1000"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0169"), std::string_view("1x0x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0180"), std::string_view("1111"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0180_2"), std::string_view("0110"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0191"), std::string_view("11xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0199"), std::string_view("1001"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXnorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0200"), std::string_view("00xx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXnorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0330"), std::string_view("0010"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0331"), std::string_view("0100"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0332"), std::string_view("00001111"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiRShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0333"), std::string_view("01000000"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiArithRShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0334"), std::string_view("00000000"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0335"), std::string_view("0010"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiRShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0336"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0337"), std::string_view("00001000"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiArithLShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0338"), std::string_view("00011100"), hldb::AnyType::LogicTypespec, Sign::Signed, vpiBinaryConst, std::string_view()},  // vpiArithRShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0339"), std::string_view("0000"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiRShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0340"), std::string_view("00000000"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0341"), std::string_view("00000000"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiRShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0342"), std::string_view("00000000000000000000000000000000"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0343"), std::string_view("00000000000000000000000000000001"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiRShiftOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0373"), std::string_view("8"), hldb::AnyType::ByteTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ByteTypespec ByteTypespec
    {std::string_view("BinaryTest_0374"), std::string_view("8"), hldb::AnyType::ShortIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortIntTypespec ShortIntTypespec
    {std::string_view("BinaryTest_0375"), std::string_view("8"), hldb::AnyType::LongIntTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp LongIntTypespec LongIntTypespec
    {std::string_view("BinaryTest_0375_2"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, 0, std::string_view()},  // vpiImplyOp IntTypespec IntTypespec
    {std::string_view("BinaryTest_0378"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0379"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0380"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0381"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0382"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0383"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0384"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0385"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0386"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0387"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0388"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0389"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0390"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0391"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0392"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0393"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0394"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0395"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0396"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0397"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0398"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0399"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0400"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0401"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0402"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0403"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0404"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0405"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0406"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0407"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0408"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0409"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0394_2"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0395_2"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0396_2"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0397_2"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0398_2"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0399_2"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0400_2"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0401_2"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0402_2"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0403_2"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0404_2"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0405_2"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0406_2"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0407_2"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0408_2"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0409_2"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0410"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0411"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0412"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0413"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0414"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0415"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0416"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0417"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0418"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0419"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0420"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0421"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0422"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0423"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0424"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0425"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0426"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0427"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0428"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0429"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0430"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0431"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0432"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0433"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0434"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0435"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0436"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0437"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0438"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0439"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0440"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0441"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiBitXNorOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0442"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0443"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0444"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0445"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0446"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0447"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0448"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0449"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0450"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0451"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0452"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0453"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0454"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0455"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0456"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0457"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0458"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0459"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0460"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0461"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0462"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0463"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0464"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0465"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0466"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0467"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0468"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0469"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0470"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0471"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0472"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0473"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGeOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0474"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0475"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0476"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0477"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0478"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0479"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0480"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0481"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0482"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0483"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0484"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0485"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0486"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0487"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0488"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0489"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0490"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0491"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0492"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0493"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0494"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0495"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0496"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0497"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0498"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0499"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0500"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0501"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0502"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0503"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0504"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0505"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiGtOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0506"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0507"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0508"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0509"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0510"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0511"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0512"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0513"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0514"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0515"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0516"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0517"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0518"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0519"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0520"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0521"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0522"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0523"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0524"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0525"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0526"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0527"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0528"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0529"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0530"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0531"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0532"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0533"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0534"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0535"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0536"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0537"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0538"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0539"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0540"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0541"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0542"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0543"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0544"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0545"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0546"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0547"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0548"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0549"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0550"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0551"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0552"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0553"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0554"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0555"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0556"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0557"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0558"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0559"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0560"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0561"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0562"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0563"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0564"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0565"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0566"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0567"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0568"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0569"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0570"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0571"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0572"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0573"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0574"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0575"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0576"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0577"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0578"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0579"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0580"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0581"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0582"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0583"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0584"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0585"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiAddOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0586"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0587"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0588"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0589"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0590"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0591"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0592"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0593"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0594"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0595"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0596"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0597"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0598"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0599"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0600"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0601"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiSubOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0602"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0603"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0604"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0605"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0606"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0607"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0608"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0609"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0610"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0611"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0612"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0613"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0614"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0615"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0616"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0617"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0618"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0619"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0620"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0621"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0622"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0623"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0624"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0625"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0626"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0627"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0628"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0629"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0630"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0631"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0632"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0633"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0634"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0635"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0636"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0637"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0638"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0639"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0640"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0641"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0642"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0643"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0644"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0645"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0646"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0647"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0648"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0649"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogAndOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0650"), std::string_view("0"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0651"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0652"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0653"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0654"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0655"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0656"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0657"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0658"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0659"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0660"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0661"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0662"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0663"), std::string_view("1"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0664"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0665"), std::string_view("x"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiLogOrOp LogicTypespec LogicTypespec
    {std::string_view("BinaryTest_0666"), std::string_view("11.5"), hldb::AnyType::ShortRealTypespec, Sign::Signed, 0, std::string_view()},  // vpiAddOp ShortRealTypespec LogicTypespec
    {std::string_view("ConcatTest_0001"), std::string_view("000000000000000000001010000000000000000000000011"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiConcatOp
    {std::string_view("CastTest_0001"), std::string_view("10"), hldb::AnyType::RealTypespec, Sign::Unchecked, vpiRealConst, std::string_view()},  // vpiCastOp int to real
    {std::string_view("ReplicationTest_0001"), std::string_view("000000000000000000000011000000000000000000000011"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultiConcatOp
    {std::string_view("ReplicationTest_0002"), std::string_view("xxxxxxxx"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiMultiConcatOp, x fill
    {std::string_view("ConditionalTest_0001"), std::string_view("0101"), hldb::AnyType::LogicTypespec, Sign::Unsigned, vpiBinaryConst, std::string_view()},  // vpiConditionOp
    {std::string_view("CaseEqTest_0001"), std::string_view("1"), std::nullopt, Sign::Unchecked, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp
    {std::string_view("CaseEqTest_0002"), std::string_view("0"), std::nullopt, Sign::Unchecked, vpiBinaryConst, std::string_view()},  // vpiCaseEqOp
    {std::string_view("CaseNeqTest_0001"), std::string_view("0"), std::nullopt, Sign::Unchecked, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp
    {std::string_view("CaseNeqTest_0002"), std::string_view("1"), std::nullopt, Sign::Unchecked, vpiBinaryConst, std::string_view()},  // vpiCaseNeqOp
    {std::string_view("TaggedPatternTest_0001"), std::string_view("0000"), std::nullopt, Sign::Unchecked, vpiBinaryConst, std::string_view(), Kind::DefaultPattern},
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

// The default-keyed tagged pattern of an assignment pattern, or nullptr.
const hldb::TaggedPattern *findDefaultPattern(const hldb::Expr *expr) {
  const hldb::Operation *const operation = any_cast<hldb::Operation>(expr);
  if ((operation == nullptr) || (operation->getOperands() == nullptr)) return nullptr;
  for (const hldb::Any *operand : *operation->getOperands()) {
    if (const hldb::TaggedPattern *const tagged = any_cast<hldb::TaggedPattern>(operand)) return tagged;
  }
  return nullptr;
}

}  // namespace

class ExprEvalOperTest : public Test, public ::testing::WithParamInterface<OperatorCase> {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ExprEvalOper.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return (m_design == nullptr) ? nullptr : hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  }

  static void checkConstant(const OperatorCase &c, const hldb::Constant *constant) {
    ASSERT_NE(constant, nullptr);
    EXPECT_EQ(constant->getValue(), c.m_value);
    if (c.m_constType != 0) EXPECT_EQ(constant->getConstType(), c.m_constType);
    if (!c.m_typespec.has_value() && (c.m_sign == Sign::Unchecked)) return;
    const hldb::Typespec *const typespec = hldb::getResolvedTypespec(constant);
    ASSERT_NE(typespec, nullptr) << "the result has no typespec";
    if (c.m_typespec.has_value()) {
      EXPECT_EQ(hldb::AnyTypeName(typespec->getAnyType()), hldb::AnyTypeName(*c.m_typespec));
    }
    if (c.m_sign != Sign::Unchecked) EXPECT_EQ(hldb::getSigned(typespec), c.m_sign == Sign::Signed);
  }
};

TEST_P(ExprEvalOperTest, Reduces) {
  const OperatorCase &c = GetParam();
  if (!c.m_skip.empty()) GTEST_SKIP() << c.m_skip;

  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(c.m_name, top->getParameters());
  ASSERT_NE(parameter, nullptr) << "localparam '" << c.m_name << "' not found";
  ASSERT_NE(parameter->getExpr(), nullptr) << "localparam '" << c.m_name << "' has no value";

  ModuleObjectProvider provider(top);
  hldb::ExprEval evaluator(&provider, true);

  switch (c.m_kind) {
    case Kind::Operation: {
      hldb::Expr *result = nullptr;
      ASSERT_TRUE(evaluator.reduceExpr(parameter->getExpr(), parameter, &result, true))
          << "the value of '" << c.m_name << "' does not reduce to a constant";
      checkConstant(c, any_cast<hldb::Constant>(result));
    } break;

    case Kind::DefaultPattern: {
      const hldb::TaggedPattern *const tagged = findDefaultPattern(parameter->getExpr());
      ASSERT_NE(tagged, nullptr) << "the assignment pattern of '" << c.m_name << "' has no default key";
      std::vector<const hldb::Any *> elements;
      ASSERT_TRUE(evaluator.reduceTaggedPattern(tagged, tagged, &elements));
      ASSERT_EQ(elements.size(), 4u) << "'{default: ...} fills each of the 4 elements (Sec 10.9.1)";
      for (const hldb::Any *element : elements) {
        const hldb::Constant *const constant = any_cast<hldb::Constant>(element);
        checkConstant(c, constant);
        if (constant != nullptr) EXPECT_EQ(constant->getSize(), 4);
      }
    } break;
  }
}

INSTANTIATE_TEST_SUITE_P(Operators, ExprEvalOperTest, ::testing::ValuesIn(kCases),
                         [](const ::testing::TestParamInfo<OperatorCase> &info) {
                           return std::string(info.param.m_name);
                         });

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
