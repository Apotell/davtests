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
//       wire [14:0] tag``one_out, tag``two_out, tag``thr_out, tag``fou_out; \
//       tag``1 tag``one(.clock(clock), .in(in), .out(tag``one_out)); \   // line 3
//       ... tag``4 tag``fou(...); integer tag``i; initial ...            // lines 4-14
//   module top; reg clock, in; integer i; localparam [20:0] pattern = ...;
//     `FOO(A) ... `FOO(D)                                         // lines 34-37
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for each of the 16 instances; the position is the line of the macro body,
//   with an "In expansion of macro" note for the line that uses the macro.
//
// Source: tests/Zachjs/basic/flatten_tb.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string>

namespace hlc {

class FlattenTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "flatten_tb_v.hlc"}); }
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

TEST_F(FlattenTbVTest, ReportsUnsupportedTypespec) {
  // lines 3-6 (macro body): tag``1 tag``one(...); ... tag``4 tag``fou(...);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("A1"), 3, 5), nullptr) << "A1 at line 3";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("A2"), 4, 5), nullptr) << "A2 at line 4";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("A3"), 5, 5), nullptr) << "A3 at line 5";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("A4"), 6, 5), nullptr) << "A4 at line 6";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("B1"), 3, 5), nullptr) << "B1 at line 3";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("B2"), 4, 5), nullptr) << "B2 at line 4";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("B3"), 5, 5), nullptr) << "B3 at line 5";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("B4"), 6, 5), nullptr) << "B4 at line 6";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("C1"), 3, 5), nullptr) << "C1 at line 3";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("C2"), 4, 5), nullptr) << "C2 at line 4";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("C3"), 5, 5), nullptr) << "C3 at line 5";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("C4"), 6, 5), nullptr) << "C4 at line 6";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("D1"), 3, 5), nullptr) << "D1 at line 3";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("D2"), 4, 5), nullptr) << "D2 at line 4";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("D3"), 5, 5), nullptr) << "D3 at line 5";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("D4"), 6, 5), nullptr) << "D4 at line 6";
}

TEST_F(FlattenTbVTest, NotesNameTheMacroExpansion) {
  {
    const Event *const event = findEvent(EventType::UnsupportedTypespec, std::string_view("A1"), 3, 5);
    ASSERT_NE(event, nullptr);
    ASSERT_FALSE(event->getNotes().empty());
    EXPECT_EQ(event->getNotes().front().m_line, 34u) << "`FOO(A)";
    EXPECT_NE(event->getNotes().front().m_text.find("FOO"), std::string::npos) << event->getNotes().front().m_text;
  }
  {
    const Event *const event = findEvent(EventType::UnsupportedTypespec, std::string_view("B1"), 3, 5);
    ASSERT_NE(event, nullptr);
    ASSERT_FALSE(event->getNotes().empty());
    EXPECT_EQ(event->getNotes().front().m_line, 35u) << "`FOO(B)";
    EXPECT_NE(event->getNotes().front().m_text.find("FOO"), std::string::npos) << event->getNotes().front().m_text;
  }
  {
    const Event *const event = findEvent(EventType::UnsupportedTypespec, std::string_view("C1"), 3, 5);
    ASSERT_NE(event, nullptr);
    ASSERT_FALSE(event->getNotes().empty());
    EXPECT_EQ(event->getNotes().front().m_line, 36u) << "`FOO(C)";
    EXPECT_NE(event->getNotes().front().m_text.find("FOO"), std::string::npos) << event->getNotes().front().m_text;
  }
  {
    const Event *const event = findEvent(EventType::UnsupportedTypespec, std::string_view("D1"), 3, 5);
    ASSERT_NE(event, nullptr);
    ASSERT_FALSE(event->getNotes().empty());
    EXPECT_EQ(event->getNotes().front().m_line, 37u) << "`FOO(D)";
    EXPECT_NE(event->getNotes().front().m_text.find("FOO"), std::string::npos) << event->getNotes().front().m_text;
  }
}

TEST_F(FlattenTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  expectWire(top, "Aone_out", 15);
  expectWire(top, "Atwo_out", 15);
  expectWire(top, "Athr_out", 15);
  expectWire(top, "Afou_out", 15);
  expectWire(top, "Bone_out", 15);
  expectWire(top, "Btwo_out", 15);
  expectWire(top, "Bthr_out", 15);
  expectWire(top, "Bfou_out", 15);
  expectWire(top, "Cone_out", 15);
  expectWire(top, "Ctwo_out", 15);
  expectWire(top, "Cthr_out", 15);
  expectWire(top, "Cfou_out", 15);
  expectWire(top, "Done_out", 15);
  expectWire(top, "Dtwo_out", 15);
  expectWire(top, "Dthr_out", 15);
  expectWire(top, "Dfou_out", 15);
  expectVariable(top, "clock", 1);
  expectVariable(top, "in", 1);
  expectVariable(top, "i", 32);
  expectVariable(top, "Ai", 32);
  expectVariable(top, "Bi", 32);
  expectVariable(top, "Ci", 32);
  expectVariable(top, "Di", 32);
}

TEST_F(FlattenTbVTest, PatternLocalparam) {
  // line 25: localparam [20:0] pattern = ...;
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Parameter *const pattern = hldb::findByName<hldb::Parameter>("pattern", top->getParameters());
  ASSERT_NE(pattern, nullptr);
  EXPECT_TRUE(pattern->getLocalParam());
  EXPECT_EQ(hldb::getBitWidth(pattern).value_or(0), 21u);
}

TEST_F(FlattenTbVTest, InstancesOfTheMacro) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getRefInstances(), nullptr);
  EXPECT_EQ(top->getRefInstances()->size(), 16u);
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("Aone", top->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 'Aone' not found";
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Aone";
    EXPECT_EQ(type->getName(), std::string_view("A1"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Atwo";
    EXPECT_EQ(type->getName(), std::string_view("A2"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Athr";
    EXPECT_EQ(type->getName(), std::string_view("A3"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Afou";
    EXPECT_EQ(type->getName(), std::string_view("A4"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Bone";
    EXPECT_EQ(type->getName(), std::string_view("B1"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Btwo";
    EXPECT_EQ(type->getName(), std::string_view("B2"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Bthr";
    EXPECT_EQ(type->getName(), std::string_view("B3"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Bfou";
    EXPECT_EQ(type->getName(), std::string_view("B4"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Cone";
    EXPECT_EQ(type->getName(), std::string_view("C1"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Ctwo";
    EXPECT_EQ(type->getName(), std::string_view("C2"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Cthr";
    EXPECT_EQ(type->getName(), std::string_view("C3"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Cfou";
    EXPECT_EQ(type->getName(), std::string_view("C4"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Done";
    EXPECT_EQ(type->getName(), std::string_view("D1"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Dtwo";
    EXPECT_EQ(type->getName(), std::string_view("D2"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Dthr";
    EXPECT_EQ(type->getName(), std::string_view("D3"));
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
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << "Dfou";
    EXPECT_EQ(type->getName(), std::string_view("D4"));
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
}

TEST_F(FlattenTbVTest, ProceduresOfTheMacro) {
  // Two initial procedures in top (lines 19, 26) and one per macro use (line 8).
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  EXPECT_EQ(top->getProcesses()->size(), 6u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
