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

// Tests for tests/SizeQueries/dut.sv: hldb::getBitWidth(), hldb::getArrayLength()
// and hldb::getRangeSize() on declarations of every kind of data type.
//
// Expected values come from IEEE 1800-2023:
//   - Sec 6.11 Table 6-8: byte 8, shortint 16, int 32, longint 64, integer 32, time 64 bits;
//     bit/logic/reg are 1 bit unless declared with packed dimensions.
//   - Sec 7.4.1: a packed array's width is the product of its packed dimensions times its
//     element width ("logic [3:0][7:0]" is 32 bits); packed arrays of enums are allowed.
//   - Sec 7.2.1 / 7.3.1 / 7.3.2: a packed struct is as wide as its members together; the
//     members of an untagged packed union all have the same width; a packed tagged union is
//     as wide as its widest member plus the tag bits.
//   - Sec 5.7.1: a signed based literal is two's complement in its own width ("4'sb1111" is -1).
//   - Sec 6.19: an enum without a base type is an int.
//   - Sec 7.4.2: "int a [5]" is the same as "int a [0:4]"; a range "[m:n]" spans |m-n|+1 elements.
//   - Sec 7.5, 7.8, 7.10: dynamic arrays, associative arrays and queues have a run-time length.
//   - Sec 6.12, 6.16, 6.14, 6.17, 7.2: real, shortreal, string, chandle, event and unpacked
//     structs are not integral, so they have no bit width.
//
// getBitWidth() is the width of one element: for an unpacked array it is the element's width,
// and getArrayLength() is the number of elements.

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/design.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/named_event.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/variable.h>

#include <cstdint>
#include <optional>
#include <string_view>

namespace hlc {

class SizeQueriesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SizeQueries.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule() {
    return hldb::findByDefName<hldb::Module>("size_queries", m_design->getAllModules());
  }

  static const hldb::Variable *getVariable(std::string_view name) {
    const hldb::Module *const module = getModule();
    return (module == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, module->getVariables());
  }

  static const hldb::Net *getNet(std::string_view name) {
    const hldb::Module *const module = getModule();
    return (module == nullptr) ? nullptr : hldb::findByName<hldb::Net>(name, module->getNets());
  }

  // The bit width of the variable named `name`; fails the test when it does not exist.
  static std::optional<uint64_t> widthOf(std::string_view name) {
    const hldb::Variable *const variable = getVariable(name);
    EXPECT_NE(variable, nullptr) << "variable '" << name << "' not found";
    return hldb::getBitWidth(variable);
  }

  static std::optional<uint64_t> lengthOf(std::string_view name) {
    const hldb::Variable *const variable = getVariable(name);
    EXPECT_NE(variable, nullptr) << "variable '" << name << "' not found";
    return hldb::getArrayLength(variable);
  }

  // The first packed range of the logic vector variable named `name`.
  static const hldb::Range *packedRangeOf(std::string_view name) {
    const hldb::LogicTypespec *const ts = hldb::getTypespec<hldb::LogicTypespec>(getVariable(name));
    if ((ts == nullptr) || (ts->getRanges() == nullptr) || ts->getRanges()->empty()) return nullptr;
    return ts->getRanges()->front();
  }

  // The range of the outermost unpacked dimension of the variable named `name`.
  static const hldb::Range *unpackedRangeOf(std::string_view name) {
    const hldb::ArrayTypespec *const ts = hldb::getTypespec<hldb::ArrayTypespec>(getVariable(name));
    return (ts == nullptr) ? nullptr : ts->getRange();
  }
};

TEST_F(SizeQueriesTest, ModuleExists) { ASSERT_NE(getModule(), nullptr); }

// ---------------------------------------------------------------------------------------------
// getBitWidth
// ---------------------------------------------------------------------------------------------

TEST_F(SizeQueriesTest, BitWidthOfPackedVectors) {
  // Sec 7.4.1: a packed vector is as wide as its range, in either direction.
  EXPECT_EQ(widthOf("l1"), std::optional<uint64_t>(1));
  EXPECT_EQ(widthOf("b4"), std::optional<uint64_t>(4));
  EXPECT_EQ(widthOf("r16"), std::optional<uint64_t>(16));
  EXPECT_EQ(widthOf("l8"), std::optional<uint64_t>(8));
  EXPECT_EQ(widthOf("l8asc"), std::optional<uint64_t>(8));
}

TEST_F(SizeQueriesTest, BitWidthOfMultiplePackedDimensions) {
  // Sec 7.4.1: logic [3:0][7:0] is 4 x 8 bits.
  EXPECT_EQ(widthOf("l32"), std::optional<uint64_t>(32));
}

TEST_F(SizeQueriesTest, BitWidthOfBoundsBeyond32Bits) {
  // Sec 7.4.1: [33'h1_0000_0003:33'h1_0000_0000] spans 4 bits.
  EXPECT_EQ(widthOf("lbig"), std::optional<uint64_t>(4));
}

TEST_F(SizeQueriesTest, BitWidthOfParameterizedBound) {
  // logic [W-1:0] with W = 8.
  EXPECT_EQ(widthOf("lw"), std::optional<uint64_t>(8));
}

TEST_F(SizeQueriesTest, BitWidthOfNegativeAndMixedSignBounds) {
  // Sec 7.4.1: a bound may be negative. [-1:-4] is 4 bits, [3:-4] is 8.
  EXPECT_EQ(widthOf("lneg"), std::optional<uint64_t>(4));
  EXPECT_EQ(widthOf("lmix"), std::optional<uint64_t>(8));
}

TEST_F(SizeQueriesTest, BitWidthOfSignedLiteralBound) {
  // Sec 5.7.1: 4'sb1111 is -1, so [4'sb1111:-2] is [-1:-2], 2 bits.
  EXPECT_EQ(widthOf("lsgn"), std::optional<uint64_t>(2));
}

TEST_F(SizeQueriesTest, BitWidthOfIntegerAtomTypes) {
  // Sec 6.11 Table 6-8.
  EXPECT_EQ(widthOf("by"), std::optional<uint64_t>(8));
  EXPECT_EQ(widthOf("si"), std::optional<uint64_t>(16));
  EXPECT_EQ(widthOf("i"), std::optional<uint64_t>(32));
  EXPECT_EQ(widthOf("li"), std::optional<uint64_t>(64));
  EXPECT_EQ(widthOf("ig"), std::optional<uint64_t>(32));
  EXPECT_EQ(widthOf("t"), std::optional<uint64_t>(64));
}

TEST_F(SizeQueriesTest, BitWidthOfNonIntegralTypesIsUnknown) {
  EXPECT_FALSE(widthOf("re").has_value());
  EXPECT_FALSE(widthOf("sre").has_value());
  EXPECT_FALSE(widthOf("s").has_value());
  EXPECT_FALSE(widthOf("ch").has_value());
  EXPECT_FALSE(widthOf("us").has_value());

  // "event ev;" declares a named event, not a variable.
  const hldb::Module *const module = getModule();
  ASSERT_NE(module, nullptr);
  const hldb::NamedEvent *const ev = hldb::findByName<hldb::NamedEvent>("ev", module->getNamedEvents());
  ASSERT_NE(ev, nullptr);
  EXPECT_FALSE(hldb::getBitWidth(ev).has_value());
}

TEST_F(SizeQueriesTest, BitWidthOfEnums) {
  // Sec 6.19: no base type means int.
  EXPECT_EQ(widthOf("e_int"), std::optional<uint64_t>(32));
  EXPECT_EQ(widthOf("e3"), std::optional<uint64_t>(3));
}

TEST_F(SizeQueriesTest, BitWidthOfPackedStructAndUnion) {
  // Sec 7.2.1: 4 + 8 bits. Sec 7.3.1: both members are 8 bits.
  EXPECT_EQ(widthOf("ps"), std::optional<uint64_t>(12));
  EXPECT_EQ(widthOf("pu"), std::optional<uint64_t>(8));
}

TEST_F(SizeQueriesTest, BitWidthOfPackedTaggedUnion) {
  // Sec 7.3.2: "The size is equal to the number of bits needed to represent the tag plus the
  // maximum of the sizes of the members": two members need 1 tag bit, the widest member is int.
  EXPECT_EQ(widthOf("vint"), std::optional<uint64_t>(33));
}

TEST_F(SizeQueriesTest, BitWidthOfPackedArrayOfStructs) {
  // Sec 7.4.1: ps_t [1:0] is two 12-bit structs.
  EXPECT_EQ(widthOf("psa"), std::optional<uint64_t>(24));
}

TEST_F(SizeQueriesTest, BitWidthOfPackedArrayOfEnums) {
  // Sec 7.4.1: e2_t [2:0] is three 2-bit enums.
  EXPECT_EQ(widthOf("ea"), std::optional<uint64_t>(6));
}

TEST_F(SizeQueriesTest, BitWidthThroughTypedef) {
  // Sec 6.18: a typedef names its type, logic [5:0].
  EXPECT_EQ(widthOf("six"), std::optional<uint64_t>(6));
}

TEST_F(SizeQueriesTest, BitWidthOfUnpackedArrayIsElementWidth) {
  EXPECT_EQ(widthOf("mem"), std::optional<uint64_t>(8));
  EXPECT_EQ(widthOf("mem2"), std::optional<uint64_t>(8));
  EXPECT_EQ(widthOf("sz"), std::optional<uint64_t>(32));
  EXPECT_EQ(widthOf("pairs"), std::optional<uint64_t>(32));
  EXPECT_EQ(widthOf("dyn"), std::optional<uint64_t>(32));
  EXPECT_EQ(widthOf("q"), std::optional<uint64_t>(32));
  EXPECT_EQ(widthOf("bq"), std::optional<uint64_t>(32));
  EXPECT_EQ(widthOf("aa"), std::optional<uint64_t>(32));
  EXPECT_EQ(widthOf("dmix"), std::optional<uint64_t>(4));
}

TEST_F(SizeQueriesTest, BitWidthOfNets) {
  // Sec 6.5, 7.4.1: a scalar net is 1 bit, a vector net as wide as its range.
  const hldb::Net *const w1 = getNet("w1");
  const hldb::Net *const w4 = getNet("w4");
  ASSERT_NE(w1, nullptr);
  ASSERT_NE(w4, nullptr);
  EXPECT_EQ(hldb::getBitWidth(w1), std::optional<uint64_t>(1));
  EXPECT_EQ(hldb::getBitWidth(w4), std::optional<uint64_t>(4));
}

TEST_F(SizeQueriesTest, BitWidthOfPorts) {
  // Sec 23.2.2: a port has the data type it is declared with.
  const hldb::Module *const module = getModule();
  ASSERT_NE(module, nullptr);
  const hldb::Port *const in4 = hldb::findByName<hldb::Port>("in4", module->getPorts());
  const hldb::Port *const out32 = hldb::findByName<hldb::Port>("out32", module->getPorts());
  ASSERT_NE(in4, nullptr);
  ASSERT_NE(out32, nullptr);
  EXPECT_EQ(hldb::getBitWidth(in4), std::optional<uint64_t>(4));
  EXPECT_EQ(hldb::getBitWidth(out32), std::optional<uint64_t>(32));
}

TEST_F(SizeQueriesTest, BitWidthOfParameters) {
  // Sec 6.20.2: a parameter has the data type it is declared with.
  const hldb::Module *const module = getModule();
  ASSERT_NE(module, nullptr);
  const hldb::Parameter *const w = hldb::findByName<hldb::Parameter>("W", module->getParameters());
  const hldb::Parameter *const p12 = hldb::findByName<hldb::Parameter>("P12", module->getParameters());
  ASSERT_NE(w, nullptr);
  ASSERT_NE(p12, nullptr);
  EXPECT_EQ(hldb::getBitWidth(w), std::optional<uint64_t>(32));
  EXPECT_EQ(hldb::getBitWidth(p12), std::optional<uint64_t>(12));
}

TEST_F(SizeQueriesTest, BitWidthOfNullIsUnknown) { EXPECT_FALSE(hldb::getBitWidth(nullptr).has_value()); }

// ---------------------------------------------------------------------------------------------
// getArrayLength
// ---------------------------------------------------------------------------------------------

TEST_F(SizeQueriesTest, ArrayLengthOfFixedUnpackedArrays) {
  EXPECT_EQ(lengthOf("mem"), std::optional<uint64_t>(4));
  // Sec 7.4.2: every unpacked dimension counts, 4 x 2.
  EXPECT_EQ(lengthOf("mem2"), std::optional<uint64_t>(8));
}

TEST_F(SizeQueriesTest, ArrayLengthOfSizeOnlyDimension) {
  // Sec 7.4.2: int sz [5] is int sz [0:4].
  EXPECT_EQ(lengthOf("sz"), std::optional<uint64_t>(5));
  EXPECT_EQ(lengthOf("szw"), std::optional<uint64_t>(8));
}

TEST_F(SizeQueriesTest, ArrayLengthCountsDimensionsOfTypedefElement) {
  // pair_t is int [2]; pairs is three of them.
  EXPECT_EQ(lengthOf("pairs"), std::optional<uint64_t>(6));
}

TEST_F(SizeQueriesTest, ArrayLengthOfRunTimeSizedArraysIsUnknown) {
  EXPECT_FALSE(lengthOf("dyn").has_value());
  EXPECT_FALSE(lengthOf("q").has_value());
  // Sec 7.10: a bounded queue "[$:7]" is still a queue; its length varies at run time.
  EXPECT_FALSE(lengthOf("bq").has_value());
  EXPECT_FALSE(lengthOf("aa").has_value());
  EXPECT_FALSE(lengthOf("dmix").has_value());
}

TEST_F(SizeQueriesTest, ArrayLengthOfNonArraysIsUnknown) {
  // Sec 7.4: packed dimensions are not array elements.
  EXPECT_FALSE(lengthOf("l8").has_value());
  EXPECT_FALSE(lengthOf("l32").has_value());
  EXPECT_FALSE(lengthOf("psa").has_value());
  EXPECT_FALSE(lengthOf("ea").has_value());
  EXPECT_FALSE(lengthOf("i").has_value());
  EXPECT_FALSE(lengthOf("re").has_value());
  EXPECT_FALSE(hldb::getArrayLength(nullptr).has_value());
}

// ---------------------------------------------------------------------------------------------
// getRangeSize
// ---------------------------------------------------------------------------------------------

TEST_F(SizeQueriesTest, RangeSizeOfDescendingAndAscendingRanges) {
  // Sec 7.4.2: the first bound may be greater than, equal to, or less than the second.
  const hldb::Range *const l8 = packedRangeOf("l8");
  const hldb::Range *const l8asc = packedRangeOf("l8asc");
  ASSERT_NE(l8, nullptr);
  ASSERT_NE(l8asc, nullptr);
  EXPECT_EQ(hldb::getRangeSize(l8), std::optional<uint64_t>(8));
  EXPECT_EQ(hldb::getRangeSize(l8asc), std::optional<uint64_t>(8));
}

TEST_F(SizeQueriesTest, RangeSizeOfParameterizedRange) {
  // Sec 6.20.2: [W-1:0] with W = 8 is [7:0].
  const hldb::Range *const lw = packedRangeOf("lw");
  ASSERT_NE(lw, nullptr);
  EXPECT_EQ(hldb::getRangeSize(lw), std::optional<uint64_t>(8));
}

TEST_F(SizeQueriesTest, RangeSizeOfNegativeAndSignedBounds) {
  // Sec 7.4.2: [-1:-4] has 4 elements, [3:-4] 8; Sec 5.7.1: [4'sb1111:-2] is [-1:-2], 2.
  const hldb::Range *const lneg = packedRangeOf("lneg");
  const hldb::Range *const lmix = packedRangeOf("lmix");
  const hldb::Range *const lsgn = packedRangeOf("lsgn");
  ASSERT_NE(lneg, nullptr);
  ASSERT_NE(lmix, nullptr);
  ASSERT_NE(lsgn, nullptr);
  EXPECT_EQ(hldb::getRangeSize(lneg), std::optional<uint64_t>(4));
  EXPECT_EQ(hldb::getRangeSize(lmix), std::optional<uint64_t>(8));
  EXPECT_EQ(hldb::getRangeSize(lsgn), std::optional<uint64_t>(2));
}

TEST_F(SizeQueriesTest, RangeSizeOfUnpackedRanges) {
  // Sec 7.4.2: [0:3] has 4 elements, and [5] is the same as [0:4].
  const hldb::Range *const mem = unpackedRangeOf("mem");
  const hldb::Range *const sz = unpackedRangeOf("sz");
  const hldb::Range *const szw = unpackedRangeOf("szw");
  ASSERT_NE(mem, nullptr);
  ASSERT_NE(sz, nullptr);
  ASSERT_NE(szw, nullptr);
  EXPECT_EQ(hldb::getRangeSize(mem), std::optional<uint64_t>(4));
  EXPECT_EQ(hldb::getRangeSize(sz), std::optional<uint64_t>(5));
  EXPECT_EQ(hldb::getRangeSize(szw), std::optional<uint64_t>(8));
}

TEST_F(SizeQueriesTest, RangeSizeOfUnsizedDimensionIsUnknown) {
  // Sec 7.5: "[]" has no bounds.
  const hldb::Range *const dyn = unpackedRangeOf("dyn");
  ASSERT_NE(dyn, nullptr);
  EXPECT_FALSE(hldb::getRangeSize(dyn).has_value());
  EXPECT_FALSE(hldb::getRangeSize(nullptr).has_value());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
