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

// IEEE 1800-2023 Sec 26.2: types, nets, variables, tasks, functions, parameters and classes may be
// declared within a package. Sec 6.20.1: in a package "the parameter keyword shall be a synonym for
// the localparam keyword", so both P (line 24) and L (line 25) are local parameters. The function f
// (lines 31-33) refers to L, which is declared in the same package.
// Source: tests/Google/chapter-26/26.2--pkg_items.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/assignment.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/package.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/task.h>
#include <hldb/typedef.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

// Collects the assignments, function calls and references of the design.
class LineCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::Any *> m_objects;

 protected:
  void visitAssignment(const hldb::Assignment *object) override { m_objects.emplace_back(object); }
  void visitFuncCall(const hldb::FuncCall *object) override { m_objects.emplace_back(object); }
  void visitRefObj(const hldb::RefObj *object) override { m_objects.emplace_back(object); }
};

class PkgItemsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_items.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The first object of class T that starts on 'line' (any column), or nullptr.
  template <typename T>
  static const T *findOnLine(uint32_t line) {
    LineCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      if (object->getStartLine() != line) continue;
      if (const T *const t = any_cast<T>(object)) return t;
    }
    return nullptr;
  }

  // The reference named 'name' that starts on 'line', or nullptr.
  static const hldb::RefObj *findRef(std::string_view name, uint32_t line) {
    LineCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      if (object->getStartLine() != line) continue;
      const hldb::RefObj *const ref = any_cast<hldb::RefObj>(object);
      if ((ref != nullptr) && (ref->getName() == name)) return ref;
    }
    return nullptr;
  }
};

TEST_F(PkgItemsTest, ParametersAreLocal) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr) << "package p not found";
  for (std::string_view name : {"P", "L"}) {
    const hldb::Parameter *const param = hldb::findByName<hldb::Parameter>(name, pkg->getParameters());
    ASSERT_NE(param, nullptr) << "parameter " << name << " not found";
    EXPECT_TRUE(param->getLocalParam()) << "6.20.1: " << name << " is a local parameter in a package";
  }
}

TEST_F(PkgItemsTest, VariableHasInitializer) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("v", pkg->getVariables());
  ASSERT_NE(v, nullptr) << "variable v not found";
  const hldb::Constant *const init = v->getExpr<hldb::Constant>();
  ASSERT_NE(init, nullptr) << "v is initialized with a constant";
  EXPECT_EQ(init->getDecompile(), std::string_view("7"));
}

TEST_F(PkgItemsTest, NetIsWire) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  const hldb::Net *const w = hldb::findByName<hldb::Net>("w", pkg->getNets());
  ASSERT_NE(w, nullptr) << "net w not found";
  EXPECT_EQ(w->getNetType(), vpiWire);
}

TEST_F(PkgItemsTest, EnumTypedefHasLiterals) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  const hldb::Typedef *const td = hldb::findByName<hldb::Typedef>("color_t", pkg->getTypedefs());
  ASSERT_NE(td, nullptr) << "typedef color_t not found";
  const hldb::EnumTypespec *const ets = hldb::getActual<hldb::EnumTypespec>(td->getAlias());
  ASSERT_NE(ets, nullptr) << "color_t is an enum type";
  ASSERT_NE(ets->getEnum(), nullptr);
  EXPECT_NE(hldb::findByName<hldb::EnumConst>("RED", ets->getEnum()->getEnumConsts()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::EnumConst>("GREEN", ets->getEnum()->getEnumConsts()), nullptr);
}

TEST_F(PkgItemsTest, TaskAndFunctionDeclared) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Task>("t", pkg->getTaskFuncs()), nullptr) << "task t not found";
  EXPECT_NE(hldb::findByName<hldb::Function>("f", pkg->getTaskFuncs()), nullptr) << "function f not found";
}

TEST_F(PkgItemsTest, ClassDeclared) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  EXPECT_NE(hldb::findByDefName<hldb::ClassDefn>("C", pkg->getClassDefns()), nullptr) << "class C not found";
}

TEST_F(PkgItemsTest, FunctionBodyRefersToLocalparam) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  const hldb::Parameter *const l = hldb::findByName<hldb::Parameter>("L", pkg->getParameters());
  ASSERT_NE(l, nullptr) << "parameter L not found";
  const hldb::RefObj *const ref = findRef("L", 32);
  ASSERT_NE(ref, nullptr) << "reference to L on line 32 not found";
  EXPECT_EQ(ref->getActual(), l) << "26.2: L in 'return a + L;' binds to the package's L";
}

TEST_F(PkgItemsTest, NoErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
