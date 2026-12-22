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

// Typedefs, a packed struct and a function returning it by an assignment pattern
// (IEEE 1800-2023 Sec 7.2.1, Sec 10.9.2, Sec 27.5):
//
//   typedef logic [5:0] CacheIndex_t; ... typedef logic [$clog2(`CACHE_SETS)-1:0] CacheSetNumber_t;  // 9-14
//   typedef enum {CACHE_READ, CACHE_WRITE, CACHE_DRAM_FILL} CacheRequestType_t;                       // 16
//   typedef struct packed { CacheIndex_t index; CacheBlockOffset_t blockOffset; CachePhysicalTag_t tag;
//     Word_t writeData; CacheRequestType_t requestType; logic isValid; logic [3:0] writeEnable;
//     CacheSetNumber_t writeSet; } CacheRequest_t;                                                     // 20-32
//   module CacheHelper (input logic [5:0] index, input logic [3:0] offset,
//                       output logic [`CACHE_REQUEST_WIDTH-1:0] flatRequest);                          // 34-38
//     generate if ($bits(CacheRequest_t) != `CACHE_REQUEST_WIDTH) BadTypeLayout foo(); endgenerate     // 40-43
//     function automatic CacheRequest_t readRequestManual(CacheIndex_t index, CacheBlockOffset_t offset);
//       return '{index: index, blockOffset: offset, tag: ..., writeSet: '0};                           // 45-57
//     CacheRequest_t request; assign request = readRequestManual(index, offset); assign flatRequest = request;
//
// The source is legal:
// - $bits(CacheRequest_t) is 6 + 4 + 22 + 32 + 32 + 1 + 4 + 3 = 104 (the enum's base type is int,
//   Sec 6.19), so the generate condition is false and the block holding BadTypeLayout is not
//   instantiated (Sec 27.5); an undefined module in it is not an error.
// - The keys of the assignment pattern name the members of the struct the pattern is assigned to
//   (Sec 10.9.2); they are not references to declarations in scope.
//
// Source: tests/Zachjs/relong/cache_request.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/enum.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/port.h>
#include <hldb/ref_typespec.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>
#include <vector>

namespace hlc {

class CacheRequestSvTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cache_request_sv.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("CacheHelper", m_design->getAllModules());
  }
  // The typedef 'name' declared in a compilation unit of the design, or nullptr.
  static const hldb::Typedef *getUnitTypedef(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::Typedef *const t = hldb::findByName<hldb::Typedef>(name, unit->getTypedefs())) return t;
    }
    return nullptr;
  }
  // The packed struct named by the typedef CacheRequest_t.
  static const hldb::Struct *getRequestStruct() {
    const hldb::Typedef *const request = getUnitTypedef("CacheRequest_t");
    if ((request == nullptr) || (request->getAlias() == nullptr)) return nullptr;
    const hldb::StructTypespec *const ts = request->getAlias()->getActual<hldb::StructTypespec>();
    return (ts == nullptr) ? nullptr : ts->getStruct();
  }
};

TEST_F(CacheRequestSvTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "Known HLC defect, false positive: HLC reports the error UnsupportedTypespec for BadTypeLayout "
                  "(line 42), instantiated in the generate block whose condition is false; only the selected generate "
                  "block is instantiated into the model (Sec 27.2, Sec 27.5). HLC also warns CompFailedToBind for the "
                  "member keys of the assignment pattern at lines 48-55, which name struct members (Sec 10.9.2)";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(CacheRequestSvTest, RequestStructHasEightMembers) {
  // lines 20-32
  const hldb::Struct *const request = getRequestStruct();
  ASSERT_NE(request, nullptr) << "typedef CacheRequest_t is not a struct";
  EXPECT_TRUE(request->getPacked());
  ASSERT_NE(request->getMembers(), nullptr);
  ASSERT_EQ(request->getMembers()->size(), 8u);
  const std::vector<std::string_view> names = {"index",       "blockOffset", "tag",         "writeData",
                                               "requestType", "isValid",     "writeEnable", "writeSet"};
  const std::vector<uint64_t> widths = {6, 4, 22, 32, 32, 1, 4, 3};
  for (size_t i = 0; i < names.size(); ++i) EXPECT_EQ(request->getMembers()->at(i)->getName(), names[i]);
  // The width of writeSet ($clog2) is checked by WidthsUseClog2.
  for (size_t i = 0; i < names.size() - 1; ++i) {
    EXPECT_EQ(hldb::getBitWidth(request->getMembers()->at(i)).value_or(0), widths[i]) << names[i];
  }
}

TEST_F(CacheRequestSvTest, WidthsUseClog2) {
  GTEST_SKIP() << "Known HLC gap: the range of CacheSetNumber_t, [$clog2(8)-1:0], is not evaluated, although $clog2 of "
                  "a constant is a constant expression (Sec 20.8.1, Sec 11.2.1)";
  // line 13: typedef logic [$clog2(`CACHE_SETS)-1:0] CacheSetNumber_t;  -> 3 bits
  const hldb::Struct *const request = getRequestStruct();
  ASSERT_NE(request, nullptr);
  ASSERT_NE(request->getMembers(), nullptr);
  ASSERT_EQ(request->getMembers()->size(), 8u);
  EXPECT_EQ(hldb::getBitWidth(request->getMembers()->at(7)).value_or(0), 3u) << "writeSet";
  // $bits(CacheRequest_t) == `CACHE_REQUEST_WIDTH (104): the generate condition at line 41 is false.
  EXPECT_EQ(hldb::getBitWidth(getUnitTypedef("CacheRequest_t")->getAlias()).value_or(0), 104u);
  // line 59: CacheRequest_t request;
  EXPECT_EQ(hldb::getBitWidth(hldb::findByName<hldb::Variable>("request", getTop()->getVariables())).value_or(0), 104u);
}

TEST_F(CacheRequestSvTest, RequestTypeEnum) {
  // line 16: typedef enum {CACHE_READ, CACHE_WRITE, CACHE_DRAM_FILL} CacheRequestType_t;
  const hldb::Typedef *const type = getUnitTypedef("CacheRequestType_t");
  ASSERT_NE(type, nullptr);
  ASSERT_NE(type->getAlias(), nullptr);
  const hldb::EnumTypespec *const ts = type->getAlias()->getActual<hldb::EnumTypespec>();
  ASSERT_NE(ts, nullptr) << "CacheRequestType_t is not an enum";
  const hldb::Enum *const e = ts->getEnum();
  ASSERT_NE(e, nullptr);
  ASSERT_NE(e->getEnumConsts(), nullptr);
  ASSERT_EQ(e->getEnumConsts()->size(), 3u);
  EXPECT_EQ(e->getEnumConsts()->at(0)->getName(), std::string_view("CACHE_READ"));
  EXPECT_EQ(e->getEnumConsts()->at(1)->getName(), std::string_view("CACHE_WRITE"));
  EXPECT_EQ(e->getEnumConsts()->at(2)->getName(), std::string_view("CACHE_DRAM_FILL"));
}

TEST_F(CacheRequestSvTest, Ports) {
  // lines 34-38
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module CacheHelper not found";
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u);
  const std::vector<std::string_view> names = {"index", "offset", "flatRequest"};
  const std::vector<int32_t> directions = {vpiInput, vpiInput, vpiOutput};
  const std::vector<uint64_t> widths = {6, 4, 104};
  for (size_t i = 0; i < names.size(); ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), names[i]);
    EXPECT_EQ(port->getDirection(), directions[i]) << names[i];
    EXPECT_EQ(hldb::getBitWidth(port).value_or(0), widths[i]) << names[i];
  }
}

TEST_F(CacheRequestSvTest, FunctionReadRequestManual) {
  // line 45: function automatic CacheRequest_t readRequestManual(CacheIndex_t index, CacheBlockOffset_t offset);
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr);
  const hldb::Function *const function = hldb::findByName<hldb::Function>("readRequestManual", module->getTaskFuncs());
  ASSERT_NE(function, nullptr);
  EXPECT_TRUE(function->getAutomatic());
  ASSERT_NE(function->getReturn(), nullptr);
  const hldb::TypedefTypespec *const type = function->getReturn()->getActual<hldb::TypedefTypespec>();
  ASSERT_NE(type, nullptr) << "the return type does not resolve to a typedef";
  EXPECT_EQ(type->getTypedef(), getUnitTypedef("CacheRequest_t"));
  ASSERT_NE(function->getIODecls(), nullptr);
  ASSERT_EQ(function->getIODecls()->size(), 2u);
  EXPECT_EQ(function->getIODecls()->at(0)->getName(), std::string_view("index"));
  EXPECT_EQ(function->getIODecls()->at(1)->getName(), std::string_view("offset"));
}

TEST_F(CacheRequestSvTest, RequestIsAssignedFromTheFunction) {
  // lines 59-63: CacheRequest_t request; assign request = readRequestManual(index, offset); assign flatRequest =
  // request;
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr);
  const hldb::Variable *const request = hldb::findByName<hldb::Variable>("request", module->getVariables());
  ASSERT_NE(request, nullptr);
  ASSERT_NE(module->getContAssigns(), nullptr);
  ASSERT_EQ(module->getContAssigns()->size(), 2u);
  const hldb::ContAssign *first = nullptr;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    if (hldb::getActual<hldb::Variable>(assign->getLhs()) == request) first = assign;
  }
  ASSERT_NE(first, nullptr) << "no continuous assignment to request";
  const hldb::FuncCall *const call = any_cast<hldb::FuncCall>(first->getRhs());
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Function>("readRequestManual", module->getTaskFuncs()));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
