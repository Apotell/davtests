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

// A macro that declares wires and instantiates modules (IEEE 1800-2023 Sec 22.5.1):
//
//   `define FOO(tag) \
//       wire [29:0] tag``one_out, tag``two_out, tag``thr_out, tag``fou_out; \
//       tag``1 tag``one(.clock(clock), .in(in), .out(tag``one_out)); \   // line 3
//       ... tag``4 tag``fou(...); integer tag``i; initial ...            // lines 4-14
//   module top; reg clock, in; integer i; localparam [40:0] pattern = ...;
//     `FOO(A) ... `FOO(H)                                         // lines 34-41
//
// The definition is in basic/flatten_three.sv, compiled with this test: module names are global (Sec 3.13),
// so each instance resolves to the definition named by the expanded macro text (Sec 23.3.2).
//
// Source: tests/Zachjs/basic/flatten_three_tb.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string>

namespace hlc {

class FlattenThreeTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "flatten_three_tb_v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
  // The net 'name' of 'module': a wire of 'width' bits.
  static void expectWire(const hldb::Module *module, std::string_view name, uint64_t width) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(name, module->getNets());
    ASSERT_NE(net, nullptr) << "net '" << name << "' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << name;
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), width) << name;
  }
  // The variable 'name' of 'module', 'width' bits wide.
  static void expectVariable(const hldb::Module *module, std::string_view name, uint64_t width) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '" << name << "' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), width) << name;
  }
  // The connection of instance 'instance' to the port named 'formal' (a connection by name).
  static const hldb::NamedArgument *getArgument(const hldb::RefInstance *instance, std::string_view formal) {
    if (instance->getArguments() == nullptr) return nullptr;
    for (const hldb::NamedArgument *const argument : *instance->getArguments()) {
      const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
      if ((low != nullptr) && (low->getName() == formal)) return argument;
    }
    return nullptr;
  }
};

TEST_F(FlattenThreeTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  expectWire(top, "Aone_out", 30);
  expectWire(top, "Atwo_out", 30);
  expectWire(top, "Athr_out", 30);
  expectWire(top, "Afou_out", 30);
  expectWire(top, "Bone_out", 30);
  expectWire(top, "Btwo_out", 30);
  expectWire(top, "Bthr_out", 30);
  expectWire(top, "Bfou_out", 30);
  expectWire(top, "Cone_out", 30);
  expectWire(top, "Ctwo_out", 30);
  expectWire(top, "Cthr_out", 30);
  expectWire(top, "Cfou_out", 30);
  expectWire(top, "Done_out", 30);
  expectWire(top, "Dtwo_out", 30);
  expectWire(top, "Dthr_out", 30);
  expectWire(top, "Dfou_out", 30);
  expectWire(top, "Eone_out", 30);
  expectWire(top, "Etwo_out", 30);
  expectWire(top, "Ethr_out", 30);
  expectWire(top, "Efou_out", 30);
  expectWire(top, "Fone_out", 30);
  expectWire(top, "Ftwo_out", 30);
  expectWire(top, "Fthr_out", 30);
  expectWire(top, "Ffou_out", 30);
  expectWire(top, "Gone_out", 30);
  expectWire(top, "Gtwo_out", 30);
  expectWire(top, "Gthr_out", 30);
  expectWire(top, "Gfou_out", 30);
  expectWire(top, "Hone_out", 30);
  expectWire(top, "Htwo_out", 30);
  expectWire(top, "Hthr_out", 30);
  expectWire(top, "Hfou_out", 30);
  expectVariable(top, "clock", 1);
  expectVariable(top, "in", 1);
  expectVariable(top, "i", 32);
  expectVariable(top, "Ai", 32);
  expectVariable(top, "Bi", 32);
  expectVariable(top, "Ci", 32);
  expectVariable(top, "Di", 32);
  expectVariable(top, "Ei", 32);
  expectVariable(top, "Fi", 32);
  expectVariable(top, "Gi", 32);
  expectVariable(top, "Hi", 32);
}

TEST_F(FlattenThreeTbVTest, PatternLocalparam) {
  // line 25: localparam [40:0] pattern = ...;
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Parameter *const pattern = hldb::findByName<hldb::Parameter>("pattern", top->getParameters());
  ASSERT_NE(pattern, nullptr);
  EXPECT_TRUE(pattern->getLocalParam());
  EXPECT_EQ(hldb::getBitWidth(pattern).value_or(0), 41u);
}

TEST_F(FlattenThreeTbVTest, InstancesOfTheMacro) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getRefInstances(), nullptr);
  EXPECT_EQ(top->getRefInstances()->size(), 32u);
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Aone", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Aone' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Aone";
    ASSERT_NE(type->getModule(), nullptr) << "A1";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("A1"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Aone.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Aone_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Aone.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Atwo", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Atwo' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Atwo";
    ASSERT_NE(type->getModule(), nullptr) << "A2";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("A2"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Atwo.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Atwo_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Atwo.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Athr", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Athr' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Athr";
    ASSERT_NE(type->getModule(), nullptr) << "A3";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("A3"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Athr.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Athr_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Athr.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Afou", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Afou' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Afou";
    ASSERT_NE(type->getModule(), nullptr) << "A4";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("A4"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Afou.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Afou_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Afou.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Bone", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Bone' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Bone";
    ASSERT_NE(type->getModule(), nullptr) << "B1";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("B1"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Bone.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Bone_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Bone.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Btwo", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Btwo' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Btwo";
    ASSERT_NE(type->getModule(), nullptr) << "B2";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("B2"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Btwo.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Btwo_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Btwo.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Bthr", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Bthr' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Bthr";
    ASSERT_NE(type->getModule(), nullptr) << "B3";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("B3"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Bthr.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Bthr_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Bthr.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Bfou", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Bfou' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Bfou";
    ASSERT_NE(type->getModule(), nullptr) << "B4";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("B4"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Bfou.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Bfou_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Bfou.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Cone", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Cone' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Cone";
    ASSERT_NE(type->getModule(), nullptr) << "C1";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("C1"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Cone.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Cone_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Cone.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Ctwo", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Ctwo' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Ctwo";
    ASSERT_NE(type->getModule(), nullptr) << "C2";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("C2"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Ctwo.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Ctwo_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Ctwo.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Cthr", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Cthr' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Cthr";
    ASSERT_NE(type->getModule(), nullptr) << "C3";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("C3"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Cthr.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Cthr_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Cthr.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Cfou", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Cfou' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Cfou";
    ASSERT_NE(type->getModule(), nullptr) << "C4";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("C4"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Cfou.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Cfou_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Cfou.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Done", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Done' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Done";
    ASSERT_NE(type->getModule(), nullptr) << "D1";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("D1"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Done.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Done_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Done.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Dtwo", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Dtwo' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Dtwo";
    ASSERT_NE(type->getModule(), nullptr) << "D2";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("D2"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Dtwo.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Dtwo_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Dtwo.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Dthr", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Dthr' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Dthr";
    ASSERT_NE(type->getModule(), nullptr) << "D3";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("D3"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Dthr.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Dthr_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Dthr.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Dfou", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Dfou' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Dfou";
    ASSERT_NE(type->getModule(), nullptr) << "D4";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("D4"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Dfou.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Dfou_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Dfou.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Eone", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Eone' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Eone";
    ASSERT_NE(type->getModule(), nullptr) << "E1";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("E1"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Eone.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Eone_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Eone.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Etwo", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Etwo' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Etwo";
    ASSERT_NE(type->getModule(), nullptr) << "E2";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("E2"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Etwo.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Etwo_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Etwo.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Ethr", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Ethr' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Ethr";
    ASSERT_NE(type->getModule(), nullptr) << "E3";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("E3"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Ethr.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Ethr_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Ethr.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Efou", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Efou' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Efou";
    ASSERT_NE(type->getModule(), nullptr) << "E4";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("E4"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Efou.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Efou_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Efou.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Fone", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Fone' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Fone";
    ASSERT_NE(type->getModule(), nullptr) << "F1";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("F1"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Fone.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Fone_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Fone.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Ftwo", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Ftwo' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Ftwo";
    ASSERT_NE(type->getModule(), nullptr) << "F2";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("F2"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Ftwo.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Ftwo_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Ftwo.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Fthr", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Fthr' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Fthr";
    ASSERT_NE(type->getModule(), nullptr) << "F3";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("F3"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Fthr.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Fthr_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Fthr.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Ffou", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Ffou' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Ffou";
    ASSERT_NE(type->getModule(), nullptr) << "F4";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("F4"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Ffou.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Ffou_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Ffou.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Gone", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Gone' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Gone";
    ASSERT_NE(type->getModule(), nullptr) << "G1";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("G1"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Gone.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Gone_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Gone.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Gtwo", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Gtwo' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Gtwo";
    ASSERT_NE(type->getModule(), nullptr) << "G2";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("G2"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Gtwo.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Gtwo_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Gtwo.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Gthr", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Gthr' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Gthr";
    ASSERT_NE(type->getModule(), nullptr) << "G3";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("G3"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Gthr.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Gthr_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Gthr.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Gfou", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Gfou' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Gfou";
    ASSERT_NE(type->getModule(), nullptr) << "G4";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("G4"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Gfou.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Gfou_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Gfou.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Hone", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Hone' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Hone";
    ASSERT_NE(type->getModule(), nullptr) << "H1";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("H1"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Hone.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Hone_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Hone.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Htwo", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Htwo' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Htwo";
    ASSERT_NE(type->getModule(), nullptr) << "H2";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("H2"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Htwo.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Htwo_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Htwo.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Hthr", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Hthr' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Hthr";
    ASSERT_NE(type->getModule(), nullptr) << "H3";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("H3"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Hthr.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Hthr_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Hthr.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Hfou", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Hfou' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Hfou";
    ASSERT_NE(type->getModule(), nullptr) << "H4";
    EXPECT_EQ(type->getModule()->getDefName(), std::string_view("H4"));
    const hldb::NamedArgument *const out = getArgument(instance, "out");
    ASSERT_NE(out, nullptr) << "Hfou.out";
    EXPECT_NE(hldb::getActual<hldb::Net>(out->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Net>(out->getHighConn()), hldb::findByName<hldb::Net>("Hfou_out", top->getNets()));
    const hldb::NamedArgument *const clock = getArgument(instance, "clock");
    ASSERT_NE(clock, nullptr) << "Hfou.clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(clock->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(clock->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  }
}

TEST_F(FlattenThreeTbVTest, ProceduresOfTheMacro) {
  // Two initial procedures in top (lines 19, 26) and one per macro use (line 8).
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  EXPECT_EQ(top->getProcesses()->size(), 10u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
