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

// Tests for 32.9--sdf-annotate.sv: $sdf_annotate called with the argument forms of Syntax 32-1.
//
// Checked: every call compiles without errors and is modeled as a system task call named
// $sdf_annotate with one argument per position written:
//   - 32.9: sdf_file alone; "If the module_instance is not specified, the SDF annotator uses the
//     module containing the call"
//   - 32.6/32.9: a module instance as the second argument (the region to annotate)
//   - 32.9: sdf_file as a string variable and as an integral variable ("a string literal, string
//     data type, or an integral data type"), and an element of an instance array as
//     module_instance ("Array indices are permitted")
//   - 32.9: optional arguments left empty
//   - 32.9: all seven arguments
//
// NOT CHECKED: what the SDF annotator does at run time (reading the file, mapping SDF constructs to
// specify paths, timing checks, specparams and interconnects, mtm_spec and scale factors, pulse
// limits, Clauses 32.3-32.8); HLC does not simulate.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/operation.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class SdfAnnotateTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "32.9--sdf-annotate.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // The $sdf_annotate call of module top that starts on 'line'.
  static const hldb::SysTaskCall *getCall(uint32_t line) {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getSysTaskCalls() == nullptr)) return nullptr;
    for (const hldb::TFCall *call : *top->getSysTaskCalls()) {
      if ((call->getAnyType() == hldb::AnyType::SysTaskCall) &&
          (call->getName() == std::string_view("$sdf_annotate")) && (call->getStartLine() == line)) {
        return static_cast<const hldb::SysTaskCall *>(call);
      }
    }
    return nullptr;
  }

  static size_t getArgumentCount(const hldb::SysTaskCall *call) {
    return (call->getArguments() == nullptr) ? 0u : call->getArguments()->size();
  }

  // The expression written at position 'index' (0-based) of 'call'.
  static const hldb::Any *getArgument(const hldb::SysTaskCall *call, size_t index) {
    if ((call->getArguments() == nullptr) || (index >= call->getArguments()->size())) return nullptr;
    return call->getArguments()->at(index)->getHighConn();
  }

  // Checks that argument 'index' of 'call' is the string literal 'text'.
  static void expectStringArgument(const hldb::SysTaskCall *call, size_t index, std::string_view text) {
    const hldb::Any *const argument = getArgument(call, index);
    ASSERT_NE(argument, nullptr) << "argument " << index;
    ASSERT_EQ(argument->getAnyType(), hldb::AnyType::Constant) << "argument " << index;
    const hldb::Constant *const constant = static_cast<const hldb::Constant *>(argument);
    EXPECT_EQ(constant->getConstType(), vpiStringConst) << "argument " << index;
    EXPECT_EQ(constant->getValue(), text) << "argument " << index;
  }

  // Checks that argument 'index' of 'call' is a reference to the instance 'name' of module top.
  static void expectInstanceArgument(const hldb::SysTaskCall *call, size_t index, std::string_view name) {
    const hldb::Any *const argument = getArgument(call, index);
    ASSERT_NE(argument, nullptr) << "argument " << index;
    ASSERT_EQ(argument->getAnyType(), hldb::AnyType::RefObj) << "argument " << index;
    const hldb::RefObj *const ref = static_cast<const hldb::RefObj *>(argument);
    EXPECT_EQ(ref->getName(), name);
    ASSERT_NE(ref->getActual(), nullptr) << name << " should bind to the instance";
    EXPECT_EQ(ref->getActual()->getAnyType(), hldb::AnyType::RefInstance) << name;
    EXPECT_EQ(ref->getActual(), hldb::findByName<hldb::RefInstance>(name, getTop()->getRefInstances())) << name;
  }

  // Checks that argument 'index' of 'call' is a reference to the variable 'name' of module top.
  static void expectVariableArgument(const hldb::SysTaskCall *call, size_t index, std::string_view name) {
    const hldb::Any *const argument = getArgument(call, index);
    ASSERT_NE(argument, nullptr) << "argument " << index;
    ASSERT_EQ(argument->getAnyType(), hldb::AnyType::RefObj) << "argument " << index;
    const hldb::RefObj *const ref = static_cast<const hldb::RefObj *>(argument);
    EXPECT_EQ(ref->getName(), name);
    ASSERT_NE(ref->getActual(), nullptr) << name << " should bind to the variable";
    EXPECT_EQ(ref->getActual()->getAnyType(), hldb::AnyType::Variable) << name;
    EXPECT_EQ(ref->getActual(), hldb::findByName<hldb::Variable>(name, getTop()->getVariables())) << name;
  }

  // Checks that argument 'index' of 'call' was left empty: a null operation.
  static void expectEmptyArgument(const hldb::SysTaskCall *call, size_t index) {
    const hldb::Any *const argument = getArgument(call, index);
    ASSERT_NE(argument, nullptr) << "argument " << index;
    ASSERT_EQ(argument->getAnyType(), hldb::AnyType::Operation) << "argument " << index;
    EXPECT_EQ(static_cast<const hldb::Operation *>(argument)->getOpType(), vpiNullOp) << "argument " << index;
  }
};

TEST_F(SdfAnnotateTest, CompilesWithoutErrors) {
  ASSERT_NE(getTop(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(SdfAnnotateTest, SdfFileOnly) {
  // 32.9: module_instance is optional; without it the module containing the call is annotated.
  const hldb::SysTaskCall *const call = getCall(32);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getDecompile(), std::string_view("$sdf_annotate(\"top.sdf\")"));
  ASSERT_EQ(getArgumentCount(call), 1u);
  expectStringArgument(call, 0, "top.sdf");
}

TEST_F(SdfAnnotateTest, ModuleInstanceAsRegion) {
  // 32.6: "Different regions of a design can be annotated from different SDF files by specifying the
  // region's hierarchy scope as the second argument to $sdf_annotate."
  const hldb::SysTaskCall *const call = getCall(34);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(getArgumentCount(call), 2u);
  expectStringArgument(call, 0, "top.sdf");
  expectInstanceArgument(call, 1, "u1");
}

TEST_F(SdfAnnotateTest, StringVariableAndInstanceArrayElement) {
  // 32.9: sdf_file "is an expression that is a string literal, string data type, or an integral data
  // type"; module_instance: "Array indices are permitted."
  const hldb::SysTaskCall *const call = getCall(36);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(getArgumentCount(call), 2u);
  expectVariableArgument(call, 0, "s");

  const hldb::Any *const argument = getArgument(call, 1);
  ASSERT_NE(argument, nullptr);
  ASSERT_EQ(argument->getAnyType(), hldb::AnyType::BitSelect);
  const hldb::BitSelect *const select = static_cast<const hldb::BitSelect *>(argument);
  EXPECT_EQ(select->getName(), std::string_view("ua"));
  EXPECT_EQ(select->getDecompile(), std::string_view("ua[1]"));
  const hldb::RefObj *const prefix = select->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  ASSERT_NE(prefix->getActual(), nullptr) << "ua should bind to the instance array";
  EXPECT_EQ(prefix->getActual()->getAnyType(), hldb::AnyType::RefInstance);
  EXPECT_EQ(prefix->getActual(), hldb::findByName<hldb::RefInstance>("ua", getTop()->getRefInstances()));
  const hldb::Constant *const index = select->getIndex<hldb::Constant>();
  ASSERT_NE(index, nullptr);
  EXPECT_EQ(index->getValue(), std::string_view("1"));
}

TEST_F(SdfAnnotateTest, IntegralVariableAndEmptyArguments) {
  // 32.9: an integral sdf_file; Syntax 32-1 lets module_instance and "config_file" be left empty
  // before "log_file".
  const hldb::SysTaskCall *const call = getCall(38);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(getArgumentCount(call), 4u);
  expectVariableArgument(call, 0, "f");
  expectEmptyArgument(call, 1);
  expectEmptyArgument(call, 2);
  expectStringArgument(call, 3, "sdf.log");
}

TEST_F(SdfAnnotateTest, AllSevenArguments) {
  // Syntax 32-1: sdf_file, module_instance, "config_file", "log_file", "mtm_spec" (Table 32-5),
  // "scale_factors" and "scale_type" (Table 32-6).
  const hldb::SysTaskCall *const call = getCall(40);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(getArgumentCount(call), 7u);
  expectStringArgument(call, 0, "top.sdf");
  expectInstanceArgument(call, 1, "u1");
  expectStringArgument(call, 2, "cfg.txt");
  expectStringArgument(call, 3, "sdf.log");
  expectStringArgument(call, 4, "MAXIMUM");
  expectStringArgument(call, 5, "1.6:1.4:1.2");
  expectStringArgument(call, 6, "FROM_MTM");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
