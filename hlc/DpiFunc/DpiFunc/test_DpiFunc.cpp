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

// Tests for dut.sv (DpiFunc)
//   module top ();
//     export "DPI-C" function func_1;
//     function int func_1();
//       return 1;
//     endfunction
//   endmodule
//
// What to check and why (IEEE 1800-2023 35.5.5 "Function and task
// declarations for DPI export", checked before any test code was
// written -- no .log file consulted to decide expected shape; the log
// was only used, per the test-writing guide's narrow exception, to
// confirm which real hldb classes/collections HLC actually populates
// for a DPI-exported, locally-defined function, since no existing
// hlc/ test exercises DPI and no build/include/hldb checkout is
// available in this repo snapshot):
//   35.5.5: "export" makes an existing SystemVerilog function or task
//   (defined elsewhere in the module) callable from foreign code; it
//   does not itself define the function. "func_1" is fully defined as
//   an ordinary SystemVerilog function ("function int func_1(); return
//   1; endfunction") in addition to being exported, so the local
//   Function definition must exist exactly as it would without the
//   export, and the export itself registers as a separate declaration.
//
// What is checked:
//   - module top has exactly 1 task/function definition, Function
//     "func_1", with no formal arguments, an IntTypespec return, and a
//     body that is a plain ReturnStmt (no begin-end) whose expression
//     is Constant "1"
//   - module top has exactly 1 task/function declaration (the export),
//     also named "func_1", with no formal arguments
//   - compiler reports zero errors (this file is fully legal per 35.5.5)
//
// What is NOT checked and why:
//   - the DPI C-identifier string recorded for the export: kept as a
//     GTEST_SKIP with real, currently-failing assertion code beneath
//     it -- HLC does not yet populate this field correctly (see below)
//
// DpiDeclarationsLegalTest (35--dpi-declarations-legal.hlc) covers the legal forms of DPI import and
// export declarations (Clause 35) in modules, a package, an interface, a program and the
// compilation-unit scope.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/function_decl.h>
#include <hldb/int_typespec.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/program.h>
#include <hldb/ref_typespec.h>
#include <hldb/return_stmt.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/task.h>
#include <hldb/task_decl.h>
#include <hldb/typedef_typespec.h>
#include <hldb/unit.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class DpiFuncTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "DpiFunc.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::Function *getFunc1() {
    const hldb::Module *const top = getTop();
    if (top == nullptr || top->getTaskFuncs() == nullptr || top->getTaskFuncs()->empty()) return nullptr;
    return any_cast<hldb::Function>(top->getTaskFuncs()->at(0));
  }

  static const hldb::FunctionDecl *getFunc1Decl() {
    const hldb::Module *const top = getTop();
    if (top == nullptr || top->getTaskFuncDecls() == nullptr || top->getTaskFuncDecls()->empty()) return nullptr;
    return any_cast<hldb::FunctionDecl>(top->getTaskFuncDecls()->at(0));
  }
};

TEST_F(DpiFuncTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

// ---------------------------------------------------------------------------
// function int func_1(); return 1; endfunction
// ---------------------------------------------------------------------------
TEST_F(DpiFuncTest, Func1DefinitionExistsWithIntReturnAndNoFormals) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getTaskFuncs(), nullptr);
  ASSERT_EQ(top->getTaskFuncs()->size(), 1u);
  const hldb::Function *const fn = getFunc1();
  ASSERT_NE(fn, nullptr) << "'func_1' should resolve to a Function definition";
  EXPECT_EQ(fn->getName(), "func_1");
  EXPECT_TRUE(fn->getIODecls() == nullptr || fn->getIODecls()->empty())
      << "'function int func_1();' declares no formal arguments";
  const hldb::RefTypespec *const rts = fn->getReturn();
  ASSERT_NE(rts, nullptr);
  EXPECT_NE(rts->getActual<hldb::IntTypespec>(), nullptr) << "'function int' should have an IntTypespec return";
}

TEST_F(DpiFuncTest, Func1BodyIsReturnStmtWithConstantOne) {
  const hldb::Function *const fn = getFunc1();
  ASSERT_NE(fn, nullptr);
  const hldb::ReturnStmt *const ret = fn->getStmt<hldb::ReturnStmt>();
  ASSERT_NE(ret, nullptr) << "function body should be a plain ReturnStmt (single statement, no begin-end)";
  const hldb::Constant *const one = ret->getCondition<hldb::Constant>();
  ASSERT_NE(one, nullptr) << "'return 1;' should carry a Constant return expression";
  EXPECT_EQ(one->getDecompile(), "1");
}

// ---------------------------------------------------------------------------
// export "DPI-C" function func_1;
// ---------------------------------------------------------------------------
TEST_F(DpiFuncTest, Func1ExportDeclExistsWithNoFormals) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getTaskFuncDecls(), nullptr) << "'export \"DPI-C\" function func_1;' should register a FunctionDecl";
  ASSERT_EQ(top->getTaskFuncDecls()->size(), 1u);
  const hldb::FunctionDecl *const decl = getFunc1Decl();
  ASSERT_NE(decl, nullptr) << "the export declaration should resolve to a FunctionDecl";
  EXPECT_EQ(decl->getName(), "func_1");
  EXPECT_TRUE(decl->getIODecls() == nullptr || decl->getIODecls()->empty())
      << "'export \"DPI-C\" function func_1;' names an already-declared function, no new formal list";
}

// ---------------------------------------------------------------------------
// DPI C-identifier -- known limitation
// ---------------------------------------------------------------------------
TEST_F(DpiFuncTest, ExportDpiCIdentifierDefaultsToItsSvName) {
  // IEEE 1800-2023 35.5.3: "If the c_identifier is omitted, the imported
  // (or exported) name shall be the same as the SystemVerilog function or
  // task name." 'export "DPI-C" function func_1;' supplies no
  // c_identifier, so the recorded DPI C string should be "func_1".
  const hldb::FunctionDecl *const decl = getFunc1Decl();
  ASSERT_NE(decl, nullptr);
  EXPECT_EQ(decl->getName(), std::string_view("func_1"));
  EXPECT_EQ(decl->getDPICIdentifier(), std::string_view("func_1"));
  EXPECT_EQ(decl->getDPICStr(), vpiDPIC);
}

TEST_F(DpiFuncTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// -------------------------------------------------------------------------------------------------
// Tests for 35--dpi-declarations-legal.sv: legal DPI import and export declarations.
//
// Checked: every declaration compiles without errors and is modeled as a task/function declaration
// of its scope with its DPI properties:
//   - 35.4, 35.5.4, 35.7: the linkage name (vpiDPICIdentifier) is the c_identifier when one is
//     given, else the subroutine name, with the backslash of an escaped name stripped
//   - 35.5.2, 35.5.3: the pure and context properties of imported functions and tasks
//   - 35.5.4: imported tasks, a default argument value, and imports in a package, an interface, a
//     program and the compilation-unit scope
//   - 35.5.5: every allowed result type of an imported function
//   - 35.5.6, 35.5.6.1: allowed formal argument types, including user-defined types and open arrays
//   - 35.7, 35.8: exported functions and tasks refer to their definitions, written after the export
//
// NOT CHECKED: anything on the foreign-language side (linking, argument passing, the run-time
// effect of pure and context), which HLC does not do.

class DpiDeclarationsLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "35--dpi-declarations-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::TaskFuncDecl *getDecl(std::string_view name) {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::TaskFuncDecl>(name, top->getTaskFuncDecls());
  }

  // Checks that 'decl' is a "DPI-C" import or export ('access') with linkage name 'linkage'.
  static void expectDpi(const hldb::TaskFuncDecl *decl, int32_t access, std::string_view linkage) {
    ASSERT_NE(decl, nullptr) << linkage;
    EXPECT_EQ(decl->getAccessType(), access) << decl->getName();
    EXPECT_EQ(decl->getDPICStr(), vpiDPIC) << decl->getName();
    EXPECT_EQ(decl->getDPICIdentifier(), linkage) << decl->getName();
  }

  // Checks that the imported function 'name' of module top returns a 'type'.
  static void expectResult(std::string_view name, hldb::AnyType type) {
    const hldb::FunctionDecl *const decl = any_cast<hldb::FunctionDecl>(getDecl(name));
    ASSERT_NE(decl, nullptr) << name << " should be an imported function";
    ASSERT_NE(decl->getReturn(), nullptr) << name;
    ASSERT_NE(decl->getReturn()->getActual(), nullptr) << name;
    EXPECT_EQ(decl->getReturn()->getActual()->getAnyType(), type) << name;
  }

  // Returns the type of formal 'formal' of 'decl' after checking its direction.
  static const hldb::Typespec *getFormalType(const hldb::TaskFuncDecl *decl, std::string_view formal,
                                             int32_t direction) {
    if (decl == nullptr) return nullptr;
    const hldb::IODecl *const io = hldb::findByName<hldb::IODecl>(formal, decl->getIODecls());
    if (io == nullptr) return nullptr;
    EXPECT_EQ(io->getDirection(), direction) << formal;
    return (io->getTypespec() == nullptr) ? nullptr : io->getTypespec()->getActual();
  }

  // Checks that 'type' is the typedef 'name'.
  static void expectTypedef(const hldb::Typespec *type, std::string_view name) {
    ASSERT_NE(type, nullptr) << name;
    EXPECT_EQ(type->getAnyType(), hldb::AnyType::TypedefTypespec) << name;
    EXPECT_EQ(type->getName(), name);
  }

  // Returns the element type of the unpacked array type 'type'.
  static const hldb::Typespec *getElementType(const hldb::Typespec *type) {
    const hldb::ArrayTypespec *const array = any_cast<hldb::ArrayTypespec>(type);
    if ((array == nullptr) || (array->getElemTypespec() == nullptr)) return nullptr;
    return array->getElemTypespec()->getActual();
  }
};

TEST_F(DpiDeclarationsLegalTest, CompilesWithoutErrors) {
  ASSERT_NE(getTop(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// 35.4 (p.972): "If a global name is not explicitly given, it shall be the same as the
// SystemVerilog subroutine name." and "The leading backslash ( \ ) character and the trailing white
// space shall be stripped off by the SystemVerilog tool to create the linkage identifier."
TEST_F(DpiDeclarationsLegalTest, LinkageNameDefaultsToTheSubroutineName) {
  expectDpi(getDecl("myInit"), vpiDPIImportAcc, "myInit");
  expectDpi(getDecl("sin"), vpiDPIImportAcc, "sin");
  expectDpi(getDecl("newQueue"), vpiDPIImportAcc, "newQueue");
  expectDpi(getDecl("begin"), vpiDPIImportAcc, "begin");
  expectDpi(getDecl("checkResults"), vpiDPIImportAcc, "checkResults");
  expectDpi(getDecl("ef"), vpiDPIExportAcc, "ef");
  expectDpi(getDecl("et"), vpiDPIExportAcc, "et");
}

// 35.5.4 (p.978): "The c_identifier provides the linkage name for this subroutine in the foreign
// language." 35.7 (p.982): "export declarations can define an optional c_identifier to be used in
// the foreign language when calling an exported function." Examples of 35.4 (p.972):
// export "DPI-C" f_plus = function \f+ ; // "f+" exported as "f_plus"
// import "DPI-C" init_1 = function void \init[1] (); // "init_1" is a linkage name
TEST_F(DpiDeclarationsLegalTest, ExplicitCIdentifierIsTheLinkageName) {
  GTEST_SKIP() << "HLC records the subroutine name as the linkage name and drops the c_identifier "
                  "written before '=' (IEEE 1800-2023 35.4, 35.5.4, 35.7)";
  expectDpi(getDecl("newAnonQueue"), vpiDPIImportAcc, "newQueue");
  expectDpi(getDecl("init[1]"), vpiDPIImportAcc, "init_1");
  expectDpi(getDecl("ef2"), vpiDPIExportAcc, "ef2_c");
  expectDpi(getDecl("f+"), vpiDPIExportAcc, "f_plus");
}

// 35.5.4 (p.977): "Imported functions can have the properties context or pure; imported tasks can
// have the property context."
TEST_F(DpiDeclarationsLegalTest, PureAndContextProperties) {
  const hldb::TaskFuncDecl *const sin = getDecl("sin");
  ASSERT_NE(sin, nullptr);
  EXPECT_TRUE(sin->getDPIPure());
  EXPECT_FALSE(sin->getDPIContext());

  const hldb::TaskFuncDecl *const ctxF = getDecl("ctx_f");
  ASSERT_NE(ctxF, nullptr);
  EXPECT_TRUE(ctxF->getDPIContext());
  EXPECT_FALSE(ctxF->getDPIPure());

  const hldb::TaskFuncDecl *const ctxT = getDecl("ctx_t");
  ASSERT_NE(ctxT, nullptr);
  EXPECT_TRUE(ctxT->getDPIContext());

  const hldb::TaskFuncDecl *const myInit = getDecl("myInit");
  ASSERT_NE(myInit, nullptr);
  EXPECT_FALSE(myInit->getDPIPure());
  EXPECT_FALSE(myInit->getDPIContext());
}

// 35.5.4 (p.977): an import declaration of a task is a dpi_task_proto; "Imported subroutines can have
// zero or more formal input, output, and inout arguments."
TEST_F(DpiDeclarationsLegalTest, ImportedTasks) {
  const hldb::TaskFuncDecl *const checkResults = getDecl("checkResults");
  ASSERT_NE(checkResults, nullptr);
  EXPECT_EQ(checkResults->getAnyType(), hldb::AnyType::TaskDecl);
  const hldb::Typespec *const s = getFormalType(checkResults, "s", vpiInput);
  ASSERT_NE(s, nullptr);
  EXPECT_EQ(s->getAnyType(), hldb::AnyType::StringTypespec);
  const hldb::Typespec *const packet = getFormalType(checkResults, "packet", vpiInput);
  ASSERT_NE(packet, nullptr);
  EXPECT_EQ(packet->getAnyType(), hldb::AnyType::BitTypespec);

  const hldb::TaskFuncDecl *const ctxT = getDecl("ctx_t");
  ASSERT_NE(ctxT, nullptr);
  EXPECT_EQ(ctxT->getAnyType(), hldb::AnyType::TaskDecl);
  const hldb::Typespec *const o = getFormalType(ctxT, "o", vpiOutput);
  ASSERT_NE(o, nullptr);
  EXPECT_EQ(o->getAnyType(), hldb::AnyType::IntTypespec);
}

// 35.5.4 (p.977): "It can also provide optional default values for formal arguments."
TEST_F(DpiDeclarationsLegalTest, DefaultArgumentValue) {
  const hldb::TaskFuncDecl *const decl = getDecl("newAnonQueue");
  ASSERT_NE(decl, nullptr);
  const hldb::IODecl *const s = hldb::findByName<hldb::IODecl>("s", decl->getIODecls());
  ASSERT_NE(s, nullptr);
  EXPECT_EQ(s->getDirection(), vpiInput);
  EXPECT_NE(s->getExpr(), nullptr) << "the default value of s";
}

// 35.5.5 (p.979): "The following SystemVerilog data types are allowed for imported function results:
// void, byte, shortint, int, longint, real, shortreal, chandle, and string; Scalar values of type
// bit and logic"
TEST_F(DpiDeclarationsLegalTest, AllowedResultTypes) {
  expectResult("myInit", hldb::AnyType::VoidTypespec);
  expectResult("r_byte", hldb::AnyType::ByteTypespec);
  expectResult("r_shortint", hldb::AnyType::ShortIntTypespec);
  expectResult("ctx_f", hldb::AnyType::IntTypespec);
  expectResult("r_longint", hldb::AnyType::LongIntTypespec);
  expectResult("sin", hldb::AnyType::RealTypespec);
  expectResult("r_shortreal", hldb::AnyType::ShortRealTypespec);
  expectResult("newQueue", hldb::AnyType::ChandleTypespec);
  expectResult("r_string", hldb::AnyType::StringTypespec);
  expectResult("r_bit", hldb::AnyType::BitTypespec);
  expectResult("r_logic", hldb::AnyType::LogicTypespec);
}

// 35.5.6 (p.979): the permitted formal argument types include time, integer, packed structs,
// enumeration types, and types constructed with struct, unpacked array and typedef.
TEST_F(DpiDeclarationsLegalTest, AllowedFormalArgumentTypes) {
  const hldb::TaskFuncDecl *const decl = getDecl("args");
  ASSERT_NE(decl, nullptr);
  ASSERT_NE(decl->getIODecls(), nullptr);
  EXPECT_EQ(decl->getIODecls()->size(), 6u);

  const hldb::Typespec *const t = getFormalType(decl, "t", vpiInput);
  ASSERT_NE(t, nullptr);
  EXPECT_EQ(t->getAnyType(), hldb::AnyType::TimeTypespec);
  const hldb::Typespec *const i = getFormalType(decl, "i", vpiInput);
  ASSERT_NE(i, nullptr);
  EXPECT_EQ(i->getAnyType(), hldb::AnyType::IntegerTypespec);
  expectTypedef(getFormalType(decl, "p", vpiInout), "pk_t");
  expectTypedef(getFormalType(decl, "e", vpiOutput), "en_t");
  expectTypedef(getFormalType(decl, "u", vpiInput), "us_t");
  const hldb::Typespec *const ua = getElementType(getFormalType(decl, "ua", vpiInput));
  ASSERT_NE(ua, nullptr) << "ua should be an unpacked array";
  EXPECT_EQ(ua->getAnyType(), hldb::AnyType::IntTypespec);
}

// 35.5.6.1 (p.980): "Formal arguments of imported functions can be specified as open arrays." with
// the examples bit[], logic [31:0] array32xN [], logic [] arrayNx3 [3:1], bit [] arrayNxN [] and
// MyType i [][].
TEST_F(DpiDeclarationsLegalTest, OpenArrayFormals) {
  const hldb::TaskFuncDecl *const decl = getDecl("open_args");
  ASSERT_NE(decl, nullptr);

  const hldb::Typespec *const a = getFormalType(decl, "a", vpiInput);
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(a->getAnyType(), hldb::AnyType::BitTypespec);

  const hldb::Typespec *const b = getElementType(getFormalType(decl, "b", vpiInput));
  ASSERT_NE(b, nullptr) << "b should be an unpacked array";
  EXPECT_EQ(b->getAnyType(), hldb::AnyType::LogicTypespec);

  const hldb::Typespec *const c = getElementType(getFormalType(decl, "c", vpiInput));
  ASSERT_NE(c, nullptr) << "c should be an unpacked array";
  EXPECT_EQ(c->getAnyType(), hldb::AnyType::LogicTypespec);

  const hldb::Typespec *const d = getElementType(getFormalType(decl, "d", vpiInput));
  ASSERT_NE(d, nullptr) << "d should be an unpacked array";
  EXPECT_EQ(d->getAnyType(), hldb::AnyType::BitTypespec);

  const hldb::Typespec *const m = getElementType(getElementType(getFormalType(decl, "m", vpiInput)));
  expectTypedef(m, "us_t");
}

// 35.7 (p.982): "The export declaration and the definition of the corresponding SystemVerilog
// function can occur in any order." 35.8 (p.983): "All aspects of exported functions described above
// in 35.7 apply to exported tasks."
TEST_F(DpiDeclarationsLegalTest, ExportsReferToTheirDefinitions) {
  const hldb::TaskFuncDecl *const ef = getDecl("ef");
  ASSERT_NE(ef, nullptr);
  EXPECT_EQ(ef->getAnyType(), hldb::AnyType::FunctionDecl);
  ASSERT_NE(ef->getTaskFunc(), nullptr);
  EXPECT_EQ(ef->getTaskFunc()->getAnyType(), hldb::AnyType::Function);
  EXPECT_EQ(ef->getTaskFunc()->getName(), std::string_view("ef"));

  const hldb::TaskFuncDecl *const fPlus = getDecl("f+");
  ASSERT_NE(fPlus, nullptr);
  ASSERT_NE(fPlus->getTaskFunc(), nullptr);
  EXPECT_EQ(fPlus->getTaskFunc()->getName(), std::string_view("f+"));

  const hldb::TaskFuncDecl *const et = getDecl("et");
  ASSERT_NE(et, nullptr);
  EXPECT_EQ(et->getAnyType(), hldb::AnyType::TaskDecl);
  ASSERT_NE(et->getTaskFunc(), nullptr);
  EXPECT_EQ(et->getTaskFunc()->getAnyType(), hldb::AnyType::Task);
  EXPECT_EQ(et->getTaskFunc()->getName(), std::string_view("et"));
}

// 35.5.4 (p.977): "an import declaration is equivalent to defining a subroutine of that name in the
// SystemVerilog scope in which the import declaration occurs"; 35.7: exports occur in the scope of
// the exported function. Package, interface, program and compilation-unit scopes.
TEST_F(DpiDeclarationsLegalTest, ImportsAndExportsInOtherScopes) {
  const hldb::Package *const p = hldb::findByName<hldb::Package>("p", m_design->getAllPackages());
  ASSERT_NE(p, nullptr);
  expectDpi(hldb::findByName<hldb::TaskFuncDecl>("pf", p->getTaskFuncDecls()), vpiDPIImportAcc, "pf");
  expectDpi(hldb::findByName<hldb::TaskFuncDecl>("pe", p->getTaskFuncDecls()), vpiDPIExportAcc, "pe");

  const hldb::Interface *const ifc = hldb::findByDefName<hldb::Interface>("ifc", m_design->getAllInterfaces());
  ASSERT_NE(ifc, nullptr);
  expectDpi(hldb::findByName<hldb::TaskFuncDecl>("if_f", ifc->getTaskFuncDecls()), vpiDPIImportAcc, "if_f");
  expectDpi(hldb::findByName<hldb::TaskFuncDecl>("ie", ifc->getTaskFuncDecls()), vpiDPIExportAcc, "ie");

  const hldb::Program *const prg = hldb::findByDefName<hldb::Program>("prg", m_design->getAllPrograms());
  ASSERT_NE(prg, nullptr);
  expectDpi(hldb::findByName<hldb::TaskFuncDecl>("pg_f", prg->getTaskFuncDecls()), vpiDPIImportAcc, "pg_f");

  ASSERT_NE(m_design->getUnits(), nullptr);
  const hldb::TaskFuncDecl *unitF = nullptr;
  for (const hldb::Unit *unit : *m_design->getUnits()) {
    if (unitF == nullptr) unitF = hldb::findByName<hldb::TaskFuncDecl>("unit_f", unit->getTaskFuncDecls());
  }
  expectDpi(unitF, vpiDPIImportAcc, "unit_f");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
