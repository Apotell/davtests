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

// A class declared inside a program, and a variable of that class (IEEE 1800-2023 Sec 24.3, Clause 8):
//
//   program test;
//     class packet;
//       rand bit [7:0] data;
//       function new();
//         data = 8'h0;
//       endfunction
//     endclass
//
//     packet p;
//     initial begin
//       p = new();
//       $display("%0d", p.data);
//     end
//   endprogram
//
// The source is legal: it shall compile without errors. A class declaration is a program item (Syntax
// 24-1, non_port_program_item). The class has a random property (Sec 18.4) and a constructor (Sec 8.7);
// the initial procedure constructs an object and reads its property through the handle (Sec 8.5).
//
// Source: tests/Google/chapter-24/24.3--program_class_declaration.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_typespec.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/initial.h>
#include <hldb/named_argument.h>
#include <hldb/program.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramClassDeclarationTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_class_declaration.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  // The (only) initial procedure of the program.
  static const hldb::Initial *getInitial() {
    const hldb::Program *const program = getProgram();
    if ((program == nullptr) || (program->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *program->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial) return static_cast<const hldb::Initial *>(process);
    }
    return nullptr;
  }

  static const hldb::ClassDefn *getPacket() {
    const hldb::Program *const program = getProgram();
    return (program == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("packet", program->getClassDefns());
  }

  // The statements of the begin-end block of the initial procedure.
  static const hldb::AnyCollection *getInitialStmts() {
    const hldb::Initial *const initial = getInitial();
    if (initial == nullptr) return nullptr;
    const hldb::Begin *const block = initial->getStmt<hldb::Begin>();
    return (block == nullptr) ? nullptr : block->getStmts();
  }
};

TEST_F(ProgramClassDeclarationTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramClassDeclarationTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramClassDeclarationTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramClassDeclarationTest, ClassIsDeclaredInTheProgram) {
  const hldb::ClassDefn *const packet = getPacket();
  ASSERT_NE(packet, nullptr) << "class 'packet' not found in program 'test'";
  EXPECT_EQ(packet->getDefName(), std::string_view("packet"));
  EXPECT_EQ(packet->getClassType(), vpiUserDefinedClass);
}

TEST_F(ProgramClassDeclarationTest, DataIsARandomBitVector) {
  const hldb::ClassDefn *const packet = getPacket();
  ASSERT_NE(packet, nullptr) << "class 'packet' not found in program 'test'";
  const hldb::Variable *const data = hldb::findByName<hldb::Variable>("data", packet->getVariables());
  ASSERT_NE(data, nullptr) << "property 'data' not found";
  EXPECT_EQ(data->getRandType(), vpiRand);
  EXPECT_TRUE(data->getIsRandomized());
  const hldb::BitTypespec *const ts = hldb::getTypespec<hldb::BitTypespec>(data);
  ASSERT_NE(ts, nullptr) << "data shall be of type bit [7:0]";
  ASSERT_NE(ts->getRanges(), nullptr);
  ASSERT_EQ(ts->getRanges()->size(), 1u);
  const hldb::Range *const range = ts->getRanges()->at(0);
  ASSERT_NE(range->getLeftExpr<hldb::Constant>(), nullptr);
  ASSERT_NE(range->getRightExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(range->getLeftExpr<hldb::Constant>()->getDecompile(), std::string_view("7"));
  EXPECT_EQ(range->getRightExpr<hldb::Constant>()->getDecompile(), std::string_view("0"));
}

TEST_F(ProgramClassDeclarationTest, ConstructorAssignsData) {
  const hldb::ClassDefn *const packet = getPacket();
  ASSERT_NE(packet, nullptr) << "class 'packet' not found in program 'test'";
  const hldb::Function *const ctor = hldb::findByName<hldb::Function>("new", packet->getMethods());
  ASSERT_NE(ctor, nullptr) << "constructor 'new' not found";
  EXPECT_TRUE(ctor->getMethod());
  const hldb::Assignment *const assign = ctor->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr) << "the constructor shall hold an assignment";
  EXPECT_TRUE(assign->getBlocking());
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("data", packet->getVariables()));
  const hldb::Constant *const value = assign->getRhs<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), std::string_view("8'h0"));
}

TEST_F(ProgramClassDeclarationTest, VariablePIsOfClassPacket) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Variable *const p = hldb::findByName<hldb::Variable>("p", program->getVariables());
  ASSERT_NE(p, nullptr) << "variable 'p' not found";
  const hldb::ClassTypespec *const ts = hldb::getTypespec<hldb::ClassTypespec>(p);
  ASSERT_NE(ts, nullptr) << "p shall be a class handle";
  EXPECT_EQ(ts->getClassDefn(), getPacket());
}

TEST_F(ProgramClassDeclarationTest, InitialConstructsAnObject) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::AnyCollection *const stmts = getInitialStmts();
  ASSERT_NE(stmts, nullptr) << "initial begin-end block not found";
  ASSERT_EQ(stmts->size(), 2u);

  // p = new();
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(stmts->at(0));
  ASSERT_NE(assign, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("p", program->getVariables()));
  const hldb::FuncCall *const call = assign->getRhs<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "the right-hand side shall call the constructor";
  EXPECT_EQ(call->getName(), std::string_view("new"));
  const hldb::ClassDefn *const packet = getPacket();
  ASSERT_NE(packet, nullptr);
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Function>("new", packet->getMethods()));
}

TEST_F(ProgramClassDeclarationTest, InitialDisplaysTheProperty) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::ClassDefn *const packet = getPacket();
  ASSERT_NE(packet, nullptr);
  const hldb::AnyCollection *const stmts = getInitialStmts();
  ASSERT_NE(stmts, nullptr) << "initial begin-end block not found";
  ASSERT_EQ(stmts->size(), 2u);

  // $display("%0d", p.data);
  const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(stmts->at(1));
  ASSERT_NE(display, nullptr);
  EXPECT_EQ(display->getName(), std::string_view("$display"));
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 2u);
  const hldb::NamedArgument *const arg = any_cast<hldb::NamedArgument>(display->getArguments()->at(1));
  ASSERT_NE(arg, nullptr);
  const hldb::RefObj *const path = arg->getHighConn<hldb::RefObj>();
  ASSERT_NE(path, nullptr);
  ASSERT_NE(path->getPathElems(), nullptr);
  ASSERT_EQ(path->getPathElems()->size(), 2u);
  EXPECT_NE(hldb::getActual<hldb::Variable>(path->getPathElems()->at(0)), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(path->getPathElems()->at(0)),
            hldb::findByName<hldb::Variable>("p", program->getVariables()));
  EXPECT_NE(hldb::getActual<hldb::Variable>(path->getPathElems()->at(1)), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(path->getPathElems()->at(1)),
            hldb::findByName<hldb::Variable>("data", packet->getVariables()));
  EXPECT_NE(hldb::getActual<hldb::Variable>(path), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(path), hldb::findByName<hldb::Variable>("data", packet->getVariables()));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
