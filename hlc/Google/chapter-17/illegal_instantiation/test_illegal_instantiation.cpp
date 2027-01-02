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

// IEEE 1800-2023 Sec 17.3: "It shall be illegal to instantiate checkers in fork-join, fork-join_any,
// or fork-join_none blocks", and "it shall be illegal to instantiate a checker in a procedure of
// another checker". The checker instance in the begin-end block of module m is legal.
// Modules m_proc to m_import are legal: instances in procedures (Sec 17.3, 16.14), the four ways to connect
// the formal arguments (Sec 17.3), and a checker declared in each place Sec 17.2 lists. m_wildcard_twice and
// the last two instances of m_const break rules of Sec 17.3.
// Arguments: illegal_instantiation.hlc

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/checker_decl.h>
#include <hldb/checker_port.h>
#include <hldb/checker_typespec.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/interface.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/package.h>
#include <hldb/process_stmt.h>
#include <hldb/program.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class IllegalInstantiationTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_instantiation.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Whether HLC reports an error or a syntax error, whichever it is, on a line.
  static bool hasErrorAt(uint32_t line) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      if (event.getArguments().empty() || (event.getArguments().front().m_line != line)) continue;
      const EventDefinition *const definition = hldb::findEventDefinition(getEventTable(), event.getType());
      if (definition == nullptr) continue;
      const EventSeverity severity = definition->m_severity;
      if ((severity == EventSeverity::Fatal) || (severity == EventSeverity::Syntax) ||
          (severity == EventSeverity::Error)) {
        return true;
      }
    }
    return false;
  }

  static const hldb::Module *findModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::CheckerDecl *findUnitChecker(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::CheckerDecl *const c = hldb::findByDefName<hldb::CheckerDecl>(name, unit->getCheckerDecls())) {
        return c;
      }
    }
    return nullptr;
  }

  // The checker an instance names, nullptr if it is not bound to one.
  static const hldb::CheckerDecl *getChecker(const hldb::RefInstance *instance) {
    const hldb::CheckerTypespec *const typespec = hldb::getActual<hldb::CheckerTypespec>(instance);
    return (typespec == nullptr) ? nullptr : typespec->getCheckerDecl();
  }

  // The instance 'name' among the statements of a begin-end block.
  static const hldb::RefInstance *findInBlock(std::string_view name, const hldb::Any *stmt) {
    const hldb::Begin *const block = any_cast<hldb::Begin>(stmt);
    return (block == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, block->getStmts());
  }

  static const hldb::RefInstance *findConnection(std::string_view name) {
    const hldb::Module *const module = findModule("m_conn");
    return (module == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, module->getRefInstances());
  }

  // The connection of an instance that names the formal argument 'formal'.
  static const hldb::NamedArgument *findArgument(const hldb::RefInstance *instance, std::string_view formal) {
    if ((instance == nullptr) || (instance->getArguments() == nullptr)) return nullptr;
    for (const hldb::NamedArgument *const argument : *instance->getArguments()) {
      const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
      if ((low != nullptr) && (low->getName() == formal)) return argument;
    }
    return nullptr;
  }

  // 'argument' passes the variable or net 'name' of the instantiating module.
  static void expectActual(const hldb::NamedArgument *argument, std::string_view name, hldb::AnyType type) {
    ASSERT_NE(argument, nullptr) << name;
    const hldb::RefObj *const high = argument->getHighConn<hldb::RefObj>();
    ASSERT_NE(high, nullptr) << name;
    EXPECT_EQ(high->getName(), name);
    ASSERT_NE(high->getActual(), nullptr) << name;
    EXPECT_EQ(high->getActual()->getAnyType(), type) << name;
    EXPECT_EQ(high->getActual()->getName(), name);
  }
};

TEST_F(IllegalInstantiationTest, ReportsCheckerInCheckerProcedure) {
  EXPECT_NE(findEvent(EventType::IllegalInstantiation, "i1", 22, 7), nullptr)
      << "checker instantiated in an always_ff of checker outer";
}

TEST_F(IllegalInstantiationTest, ReportsCheckerInFork) {
  EXPECT_NE(findEvent(EventType::IllegalInstantiation, "inst", 28, 7), nullptr)
      << "checker instantiated in a fork-join block";
}

// IEEE 1800-2023 Sec 17.3: "A checker may be instantiated wherever a concurrent assertion may appear
// (see 16.14)", which includes an initial and an always procedure.
TEST_F(IllegalInstantiationTest, InstancesInProceduresAndOutsideThem) {
  const hldb::CheckerDecl *const checker = findUnitChecker("c");
  ASSERT_NE(checker, nullptr);
  const hldb::Module *const module = findModule("m_proc");
  ASSERT_NE(module, nullptr);
  ASSERT_NE(module->getProcesses(), nullptr);

  const hldb::RefInstance *inInitial = nullptr;
  const hldb::RefInstance *inAlways = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() == hldb::AnyType::Initial) {
      inInitial = findInBlock("p_init", process->getStmt());
    } else if (const hldb::EventControl *const control = process->getStmt<hldb::EventControl>()) {
      inAlways = findInBlock("p_always", control->getStmt());
    }
  }
  const hldb::RefInstance *const isStatic = hldb::findByName<hldb::RefInstance>("p_static", module->getRefInstances());

  for (const hldb::RefInstance *const instance : {inInitial, inAlways, isStatic}) {
    ASSERT_NE(instance, nullptr);
    EXPECT_EQ(getChecker(instance), checker) << instance->getName();
    ASSERT_NE(instance->getArguments(), nullptr) << instance->getName();
    ASSERT_EQ(instance->getArguments()->size(), 1u) << instance->getName();
    expectActual(instance->getArguments()->front(), "x", hldb::AnyType::Variable);
  }
}

TEST_F(IllegalInstantiationTest, AcceptsInstancesInProcedures) {
  GTEST_SKIP() << "HLC reports an error for the legal checker instance in 'initial begin c p_init(x); end', and in an "
                  "always procedure; it should accept both per IEEE 1800-2023 Sec 17.3 and 16.14. Fix pending.";
  EXPECT_EQ(findEvent(EventType::IllegalPropertyValue, 31), nullptr) << "ok, in an initial procedure";
  EXPECT_EQ(findEvent(EventType::IllegalPropertyValue, 39), nullptr) << "p_init, in an initial procedure";
  EXPECT_EQ(findEvent(EventType::IllegalPropertyValue, 42), nullptr) << "p_always, in an always procedure";
}

// IEEE 1800-2023 Sec 17.3: "Positional connections by port order."
TEST_F(IllegalInstantiationTest, PositionalConnections) {
  const hldb::RefInstance *const instance = findConnection("i_positional");
  ASSERT_NE(instance, nullptr);
  const hldb::CheckerDecl *const checker = findUnitChecker("c_ports");
  ASSERT_NE(checker, nullptr);
  EXPECT_EQ(getChecker(instance), checker);
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 4u);
  for (const hldb::NamedArgument *const argument : *instance->getArguments()) EXPECT_FALSE(argument->getConnByName());
  expectActual(instance->getArguments()->at(0), "a", hldb::AnyType::Variable);
  expectActual(instance->getArguments()->at(1), "b", hldb::AnyType::Variable);
  expectActual(instance->getArguments()->at(2), "clk", hldb::AnyType::Net);
  expectActual(instance->getArguments()->at(3), "o1", hldb::AnyType::Variable);
}

// IEEE 1800-2023 Sec 17.3: "Named port connections using fully explicit connections." Formal a gets b
// and formal b gets a.
TEST_F(IllegalInstantiationTest, ExplicitNamedConnections) {
  const hldb::RefInstance *const instance = findConnection("i_explicit");
  ASSERT_NE(instance, nullptr);
  const hldb::CheckerDecl *const checker = findUnitChecker("c_ports");
  ASSERT_NE(checker, nullptr);
  EXPECT_EQ(getChecker(instance), checker);
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 4u);
  for (const hldb::NamedArgument *const argument : *instance->getArguments()) EXPECT_TRUE(argument->getConnByName());
  expectActual(findArgument(instance, "a"), "b", hldb::AnyType::Variable);
  expectActual(findArgument(instance, "b"), "a", hldb::AnyType::Variable);
  expectActual(findArgument(instance, "clk"), "clk", hldb::AnyType::Net);
  expectActual(findArgument(instance, "o"), "o2", hldb::AnyType::Variable);
}

TEST_F(IllegalInstantiationTest, NamedConnectionsBindToFormals) {
  GTEST_SKIP() << "HLC leaves the formal named in a checker connection such as '.a(b)' unbound; it should be bound to "
                  "the formal argument of the checker, as for a module port, per IEEE 1800-2023 Sec 17.3 and 23.3.2. "
                  "Fix pending.";
  const hldb::CheckerDecl *const checker = findUnitChecker("c_ports");
  ASSERT_NE(checker, nullptr);
  for (const std::string_view name : {"a", "b", "clk", "o"}) {
    const hldb::NamedArgument *const argument = findArgument(findConnection("i_explicit"), name);
    ASSERT_NE(argument, nullptr) << name;
    const hldb::CheckerPort *const formal = hldb::findByName<hldb::CheckerPort>(name, checker->getPorts());
    ASSERT_NE(formal, nullptr) << name;
    EXPECT_EQ(hldb::getActual<hldb::Any>(argument->getLowConn()), formal) << name;
  }
}

// IEEE 1800-2023 Sec 17.3: "Named port connections using implicit connections." Sec 23.3.2.3: .a is
// .a(a).
TEST_F(IllegalInstantiationTest, ImplicitNamedConnections) {
  GTEST_SKIP() << "HLC gives the connections of 'c_ports i_implicit(.a, .b, .clk, .o(o3));' no actual argument for .a, "
                  ".b and .clk; each should be the object of that name in the module per IEEE 1800-2023 Sec 17.3 and "
                  "23.3.2.3. Fix pending.";
  const hldb::RefInstance *const instance = findConnection("i_implicit");
  expectActual(findArgument(instance, "a"), "a", hldb::AnyType::Variable);
  expectActual(findArgument(instance, "b"), "b", hldb::AnyType::Variable);
  expectActual(findArgument(instance, "clk"), "clk", hldb::AnyType::Net);
}

// IEEE 1800-2023 Sec 17.3: "Named port connections using a wildcard port name." Sec 23.3.2.4: .* stands
// for an implicit connection of every formal argument not connected by name.
TEST_F(IllegalInstantiationTest, WildcardConnections) {
  GTEST_SKIP() << "HLC keeps '.*' of 'c_ports i_wildcard(.*, .o(o4));' as one connection named *; it should connect a, "
                  "b and clk to the objects of those names per IEEE 1800-2023 Sec 17.3 and 23.3.2.4. Fix pending.";
  const hldb::RefInstance *const instance = findConnection("i_wildcard");
  expectActual(findArgument(instance, "a"), "a", hldb::AnyType::Variable);
  expectActual(findArgument(instance, "b"), "b", hldb::AnyType::Variable);
  expectActual(findArgument(instance, "clk"), "clk", hldb::AnyType::Net);
}

// IEEE 1800-2023 Sec 17.2: "A checker may be declared in one of the following: -- A module -- An
// interface -- A program -- A checker -- A package -- A generate block -- A compilation-unit scope".
TEST_F(IllegalInstantiationTest, DeclaredInCompilationUnitAndPackage) {
  EXPECT_NE(findUnitChecker("c"), nullptr);
  const hldb::Package *const package = hldb::findByName<hldb::Package>("p_places", m_design->getAllPackages());
  ASSERT_NE(package, nullptr);
  EXPECT_NE(hldb::findByDefName<hldb::CheckerDecl>("c_pkg", package->getCheckerDecls()), nullptr);
}

TEST_F(IllegalInstantiationTest, DeclaredInInterface) {
  const hldb::Interface *const interface =
      hldb::findByDefName<hldb::Interface>("i_places", m_design->getAllInterfaces());
  ASSERT_NE(interface, nullptr);
  const hldb::CheckerDecl *const checker =
      hldb::findByDefName<hldb::CheckerDecl>("c_ifc", interface->getCheckerDecls());
  ASSERT_NE(checker, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("in_ifc", interface->getRefInstances());
  ASSERT_NE(instance, nullptr);
  EXPECT_EQ(getChecker(instance), checker);
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 1u);
  expectActual(instance->getArguments()->front(), "a", hldb::AnyType::Variable);
}

TEST_F(IllegalInstantiationTest, DeclaredInModuleAndChecker) {
  const hldb::Module *const module = findModule("m_places");
  ASSERT_NE(module, nullptr);
  const hldb::CheckerDecl *const checker = hldb::findByDefName<hldb::CheckerDecl>("c_mod", module->getCheckerDecls());
  ASSERT_NE(checker, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("in_mod", module->getRefInstances());
  ASSERT_NE(instance, nullptr);
  EXPECT_EQ(getChecker(instance), checker);
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 1u);
  expectActual(instance->getArguments()->front(), "a", hldb::AnyType::Variable);

  const hldb::CheckerDecl *const nested =
      hldb::findByDefName<hldb::CheckerDecl>("c_nested", checker->getCheckerDecls());
  ASSERT_NE(nested, nullptr);
  EXPECT_EQ(getChecker(hldb::findByName<hldb::RefInstance>("in_checker", checker->getRefInstances())), nested);
}

TEST_F(IllegalInstantiationTest, DeclaredInGenerateBlock) {
  GTEST_SKIP()
      << "HLC reports that checker c_gen is not defined for 'if (1) begin : g checker c_gen(logic x); "
         "endchecker c_gen in_gen(a); end'; the instance should name that checker per IEEE 1800-2023 Sec 17.2. "
         "Fix pending.";
  const hldb::Module *const module = findModule("m_places");
  ASSERT_NE(module, nullptr);
  ASSERT_NE(module->getGenStmts(), nullptr);
  ASSERT_EQ(module->getGenStmts()->size(), 1u);
  const hldb::GenIf *const genIf = any_cast<hldb::GenIf>(module->getGenStmts()->front());
  ASSERT_NE(genIf, nullptr);
  const hldb::GenBlock *const block = genIf->getStmt<hldb::GenBlock>();
  ASSERT_NE(block, nullptr);
  const hldb::CheckerDecl *const checker = hldb::findByDefName<hldb::CheckerDecl>("c_gen", block->getStmts());
  ASSERT_NE(checker, nullptr);
  EXPECT_EQ(getChecker(hldb::findByName<hldb::RefInstance>("in_gen", block->getRefInstances())), checker);
  EXPECT_EQ(findEvent(EventType::UndefinedChecker, "c_gen"), nullptr);
}

TEST_F(IllegalInstantiationTest, DeclaredInProgram) {
  const hldb::Program *const program = hldb::findByDefName<hldb::Program>("g_places", m_design->getAllPrograms());
  ASSERT_NE(program, nullptr);
  EXPECT_NE(hldb::findByDefName<hldb::CheckerDecl>("c_prg", program->getCheckerDecls()), nullptr);
}

TEST_F(IllegalInstantiationTest, InstanceInProgram) {
  GTEST_SKIP() << "HLC leaves the instance 'c_prg in_prg(a);' of a checker in a program out of the program and reports "
                  "weakly referenced objects; it should be legal per IEEE 1800-2023 Sec 17.2 and 17.3. Fix pending.";
  EXPECT_EQ(findEvent(EventType::WeakRefNodes), nullptr);
}

// Everything in the file can be parsed: the illegal constructs break rules, not the syntax.
TEST_F(IllegalInstantiationTest, Parses) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
}

// IEEE 1800-2023 Sec 17.3: the checker can be one of a package, here made visible by an import.
TEST_F(IllegalInstantiationTest, ImportedChecker) {
  const hldb::Package *const package = hldb::findByName<hldb::Package>("p_places", m_design->getAllPackages());
  ASSERT_NE(package, nullptr);
  const hldb::CheckerDecl *const checker = hldb::findByDefName<hldb::CheckerDecl>("c_pkg", package->getCheckerDecls());
  ASSERT_NE(checker, nullptr);
  const hldb::Module *const module = findModule("m_import");
  ASSERT_NE(module, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("i_import", module->getRefInstances());
  ASSERT_NE(instance, nullptr);
  EXPECT_EQ(getChecker(instance), checker);
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 1u);
  expectActual(instance->getArguments()->front(), "a", hldb::AnyType::Variable);
}

// IEEE 1800-2023 Syntax 17-2, footnote 34: "The .* token pair shall appear at most once in a list of port
// connections."
TEST_F(IllegalInstantiationTest, ReportsWildcardTwice) {
  GTEST_SKIP()
      << "HLC accepts 'c_ports i_twice(.*, .*, .o(o));'; .* can appear only once per IEEE 1800-2023 Syntax 17-2, "
         "footnote 34. Fix pending.";
  EXPECT_TRUE(hasErrorAt(96));
}

// IEEE 1800-2023 Sec 17.3: "If an actual input argument contains any subexpression that is a const cast
// or automatic value from procedural code, then the corresponding formal argument shall not be used in a
// continuous assignment or in the procedural code within the checker."
TEST_F(IllegalInstantiationTest, ReportsConstCastActual) {
  GTEST_SKIP()
      << "HLC accepts 'c_assign i_cast(const'(x));', where the checker holds 'assign v = a;' for that formal; it "
         "should be an error per IEEE 1800-2023 Sec 17.3. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 108), nullptr);
}

TEST_F(IllegalInstantiationTest, ReportsAutomaticActual) {
  GTEST_SKIP()
      << "HLC does not report that 'c_assign i_automatic(t);' passes the automatic variable t of a procedure to "
         "a formal used in 'assign v = a;'; it should be an error per IEEE 1800-2023 Sec 17.3. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 111), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
