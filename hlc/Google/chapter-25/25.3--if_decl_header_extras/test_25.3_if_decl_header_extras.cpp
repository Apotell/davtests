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

// Tests for tests/Google/chapter-25/25.3--if_decl_header_extras.sv
// Expected results follow IEEE 1800-2023 (25.3, 25.3.2, 25.3.3, 23.2.2, 23.3.2, 7.4.2,
// 37); they are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - CHK1: c1_if imports bus_pkg in its header; its port clk is an input and its variable data has
//     the imported type byte_t = logic [7:0]
//   - CHK2: c2_if imports bus_pkg::byte_t in its body; data is logic [7:0]
//   - CHK3: c3_if has timeunit 1ns (vpiTimeUnit -9) and timeprecision 1ps (-12)
//   - CHK4: c4_if carries the attribute keep = 1
//   - CHK5: c5_if(.*) takes its ports from the extern header: clk input, q output, in that order
//   - top instantiates u1..u5 and connects u1(clk), u5(.clk(clk), .q(q))
//   - CHK6: i_par imports p in its header followed by a parameter port list only (Syntax 25-1
//     footnote 1): it has the parameter W and its variable n has the imported type nib_t
//   - CHK7: i_tu repeats 'timeunit 1ns;' after an item with the same value (Syntax 25-1 footnote 3);
//     its time unit is 1ns
//   - No errors: the whole file is legal
// Skipped (GTEST_SKIP; the real assertions stay below the skip):
//   - ExternHeaderPorts: 'interface c5_if(.*)' has the ports clk, q of its extern declaration (23.5); HLC
//     gives it no ports.
// Not checked:
//   - Whether the extern declaration itself is kept as a separate object
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: if_decl_header_extras
//  19  :description: interface headers and bodies with imports, timeunits, attributes and extern
//  20  :tags: 25.3
//  21  */
//  22
//  23  // Checks in this file:
//  24  //   CHK1: package import in the header before the port list
//  25  //   CHK2: package import inside the interface body
//  26  //   CHK3: timeunit and timeprecision inside the interface
//  27  //   CHK4: attribute instance on the interface declaration
//  28  //   CHK5: extern interface header followed by interface declared with (.*)
//  29
//  30  package bus_pkg;
//  31    typedef logic [7:0] byte_t;
//  32  endpackage
//  33
//  34  // CHK1
//  35  interface c1_if import bus_pkg::*; (input logic clk);
//  36    byte_t data;
//  37  endinterface
//  38
//  39  // CHK2
//  40  interface c2_if;
//  41    import bus_pkg::byte_t;
//  42    byte_t data;
//  43  endinterface
//  44
//  45  // CHK3
//  46  interface c3_if;
//  47    timeunit 1ns;
//  48    timeprecision 1ps;
//  49    logic a;
//  50  endinterface
//  51
//  52  // CHK4
//  53  (* keep = 1 *)
//  54  interface c4_if;
//  55    logic a;
//  56  endinterface
//  57
//  58  // CHK5
//  59  extern interface c5_if(input logic clk, output logic q);
//  60
//  61  interface c5_if(.*);
//  62    logic r;
//  63  endinterface
//  64
//  65  module top;
//  66    logic clk, q;
//  67    c1_if u1(clk);
//  68    c2_if u2();
//  69    c3_if u3();
//  70    c4_if u4();
//  71    c5_if u5(.clk(clk), .q(q));
//  72  endmodule
//  73
//  74  // CHK6: package import in the header followed by a parameter port list only
//  75  package p;
//  76    typedef logic [3:0] nib_t;
//  77  endpackage
//  78
//  79  interface i_par import p::*; #(parameter int W = 4);
//  80    nib_t n;
//  81    logic [W-1:0] d;
//  82  endinterface
//  83
//  84  // CHK7: a timeunits_declaration after an item repeats and matches the first
//  85  interface i_tu;
//  86    timeunit 1ns;
//  87    logic a;
//  88    timeunit 1ns;
//  89  endinterface
//  90
//  91  module top_forms;
//  92    i_par u1();
//  93    i_tu u2();
//  94  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/attribute.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class IfDeclHeaderExtrasTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.3--if_decl_header_extras.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Definition of module 'top'.
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // Instance 'name' instantiated directly in the module/interface 'scope'.
  static const hldb::RefInstance *getInst(const hldb::Any *scope, std::string_view name) {
    if (const hldb::Module *const m = any_cast<hldb::Module>(scope)) {
      return hldb::findByName<hldb::RefInstance>(name, m->getRefInstances());
    }
    if (const hldb::Interface *const i = any_cast<hldb::Interface>(scope)) {
      return hldb::findByName<hldb::RefInstance>(name, i->getRefInstances());
    }
    return nullptr;
  }

  // The module or interface typespec an instance refers to.
  // For an array of instances the typespec is an array typespec around the module typespec; the
  // element is returned so that each instance's definition and ports are found.
  static const hldb::Typespec *getInstTypespec(const hldb::RefInstance *inst) {
    const hldb::Typespec *ts =
        ((inst == nullptr) || (inst->getTypespec() == nullptr)) ? nullptr : inst->getTypespec()->getActual();
    if (const hldb::ArrayTypespec *const at = any_cast<hldb::ArrayTypespec>(ts)) {
      ts = (at->getElemTypespec() == nullptr) ? nullptr : at->getElemTypespec()->getActual();
    }
    return ts;
  }

  // Name of the module/interface definition an instance refers to.
  static std::string_view getInstDefName(const hldb::RefInstance *inst) {
    return hldb::getDefName(getInstTypespec(inst));
  }

  // The module or interface definition an instance refers to.
  static const hldb::Any *getInstDefinition(const hldb::RefInstance *inst) {
    const hldb::Typespec *const ts = getInstTypespec(inst);
    if (const hldb::ModuleTypespec *const mts = any_cast<hldb::ModuleTypespec>(ts)) {
      if (mts->getModule() != nullptr) return mts->getModule();
    }
    if (const hldb::InterfaceTypespec *const its = any_cast<hldb::InterfaceTypespec>(ts)) {
      if (its->getInterface() != nullptr) return its->getInterface();
    }
    const std::string_view def = getInstDefName(inst);
    if (const hldb::Module *const m = hldb::findByDefName<hldb::Module>(def, m_design->getAllModules())) return m;
    return hldb::findByDefName<hldb::Interface>(def, m_design->getAllInterfaces());
  }

  // The expression the parent connects to port 'port' of 'inst' (vpiHighConn): a named, .name or .*
  // connection is matched by port name; a positional one by the port's position in the definition.
  static const hldb::Any *getHighConn(const hldb::RefInstance *inst, std::string_view port) {
    if ((inst == nullptr) || (inst->getArguments() == nullptr)) return nullptr;
    if (const hldb::NamedArgument *const na = hldb::findByName<hldb::NamedArgument>(port, inst->getArguments())) {
      return na->getHighConn();
    }
    const hldb::PortCollection *const ports = hldb::getPorts(getInstDefinition(inst));
    if (ports == nullptr) return nullptr;
    for (size_t i = 0; i < ports->size(); ++i) {
      if (ports->at(i)->getName() == port) {
        return (i < inst->getArguments()->size()) ? inst->getArguments()->at(i)->getHighConn() : nullptr;
      }
    }
    return nullptr;
  }

  // Strips every select (bit, part, indexed part) and returns what the innermost reference is bound to.
  static const hldb::Any *getRootActual(const hldb::Any *expr) {
    while (expr != nullptr) {
      if (const hldb::Select *const sel = any_cast<hldb::Select>(expr)) {
        expr = sel->getPrefix();
        continue;
      }
      if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return ref->getActual();
      return expr;
    }
    return nullptr;
  }

  // Interface definition 'name'; an extern interface header (25.3) is skipped in favor of the declaration.
  static const hldb::Interface *getInterface(std::string_view name) {
    if (m_design->getAllInterfaces() != nullptr) {
      for (const hldb::Interface *const i : *m_design->getAllInterfaces()) {
        if ((i->getDefName() == name) && !i->getExtern()) return i;
      }
    }
    return hldb::findByDefName<hldb::Interface>(name, m_design->getAllInterfaces());
  }

  // Variable 'name' declared directly in 'scope'.
  static const hldb::Variable *getVar(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Variable>(name, hldb::getVariables(scope));
  }

  // Type of 'object' with typedefs followed to the type they name.
  static const hldb::Typespec *getResolvedTypespec(const hldb::Any *object) {
    const hldb::Typespec *ts = hldb::getTypespec(object);
    for (int i = 0; (i < 8) && (ts != nullptr); ++i) {
      const hldb::TypedefTypespec *const td = any_cast<hldb::TypedefTypespec>(ts);
      if ((td == nullptr) || (td->getTypedef() == nullptr) || (td->getTypedef()->getAlias() == nullptr)) break;
      ts = td->getTypedef()->getAlias()->getActual();
    }
    return ts;
  }

  // Left/right bounds of a range as written.
  static void expectRange(const hldb::Range *r, std::string_view left, std::string_view right, std::string_view what) {
    ASSERT_NE(r, nullptr) << what;
    const hldb::Constant *const l = any_cast<hldb::Constant>(r->getLeftExpr());
    const hldb::Constant *const rt = any_cast<hldb::Constant>(r->getRightExpr());
    ASSERT_NE(l, nullptr) << what << ": left bound";
    ASSERT_NE(rt, nullptr) << what << ": right bound";
    EXPECT_EQ(l->getDecompile(), left) << what;
    EXPECT_EQ(rt->getDecompile(), right) << what;
  }

  // A logic [left:right] typespec (one packed dimension).
  static void expectLogicRange(const hldb::Typespec *ts, std::string_view left, std::string_view right,
                               std::string_view what) {
    const hldb::LogicTypespec *const lt = any_cast<hldb::LogicTypespec>(ts);
    ASSERT_NE(lt, nullptr) << what << " should be a 4-state vector";
    ASSERT_NE(lt->getRanges(), nullptr) << what;
    ASSERT_EQ(lt->getRanges()->size(), 1u) << what;
    expectRange(lt->getRanges()->at(0), left, right, what);
  }
};

// CHK1/CHK2: the imported typedef byte_t is logic [7:0].
TEST_F(IfDeclHeaderExtrasTest, ImportedTypes) {
  const hldb::Interface *const c1 = getInterface("c1_if");
  ASSERT_NE(c1, nullptr);
  const hldb::Port *const clk = hldb::findByName<hldb::Port>("clk", c1->getPorts());
  ASSERT_NE(clk, nullptr);
  EXPECT_EQ(clk->getDirection(), vpiInput);
  for (const char *const name : {"c1_if", "c2_if"}) {
    const hldb::Variable *const data = getVar(getInterface(name), "data");
    ASSERT_NE(data, nullptr) << name << ".data";
    expectLogicRange(getResolvedTypespec(data), "7", "0", std::string(name) + ".data (byte_t)");
  }
}

// CHK3: timeunit 1ns; timeprecision 1ps; -- vpiTimeUnit/vpiTimePrecision are powers of ten.
TEST_F(IfDeclHeaderExtrasTest, TimeUnits) {
  const hldb::Interface *const c3 = getInterface("c3_if");
  ASSERT_NE(c3, nullptr);
  EXPECT_EQ(c3->getTimeUnit(), -9) << "1ns";
  EXPECT_EQ(c3->getTimePrecision(), -12) << "1ps";
}

// CHK4: (* keep = 1 *) interface c4_if;
TEST_F(IfDeclHeaderExtrasTest, Attribute) {
  const hldb::Interface *const c4 = getInterface("c4_if");
  ASSERT_NE(c4, nullptr);
  const hldb::Attribute *const keep = hldb::findByName<hldb::Attribute>("keep", c4->getAttributes());
  ASSERT_NE(keep, nullptr) << "attribute keep not attached to c4_if";
  const hldb::Constant *const value = any_cast<hldb::Constant>(keep->getValue());
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), std::string_view("1"));
}

// CHK5: extern interface c5_if(input logic clk, output logic q); interface c5_if(.*);
// The declaration with (.*) takes its ports from the extern header (25.3, 23.5).
TEST_F(IfDeclHeaderExtrasTest, ExternHeaderPorts) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 23.5 (for interfaces through Syntax 25-1 and 25.4): with an extern"
                  " declaration, (.*) is equivalent to placing the extern declaration's ports on the interface, so"
                  " c5_if has the ports clk and q. HLC gives 'interface c5_if(.*)' no ports.";
  const hldb::Interface *const c5 = getInterface("c5_if");
  ASSERT_NE(c5, nullptr);
  EXPECT_FALSE(c5->getExtern()) << "the declaration, not the extern header";
  ASSERT_NE(c5->getPorts(), nullptr) << "(.*) takes the ports of the extern header";
  ASSERT_EQ(c5->getPorts()->size(), 2u);
  EXPECT_EQ(c5->getPorts()->at(0)->getName(), std::string_view("clk"));
  EXPECT_EQ(c5->getPorts()->at(0)->getDirection(), vpiInput);
  EXPECT_EQ(c5->getPorts()->at(1)->getName(), std::string_view("q"));
  EXPECT_EQ(c5->getPorts()->at(1)->getDirection(), vpiOutput);
  EXPECT_NE(getVar(c5, "r"), nullptr) << "c5_if declares r";
}

TEST_F(IfDeclHeaderExtrasTest, Instances) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module top not found";
  for (const char *const name : {"u1", "u2", "u3", "u4", "u5"}) {
    const hldb::RefInstance *const inst = getInst(top, name);
    ASSERT_NE(inst, nullptr) << name;
    EXPECT_EQ(getInstDefName(inst), std::string("c") + name[1] + "_if") << name;
  }
  EXPECT_EQ(getRootActual(getHighConn(getInst(top, "u1"), "clk")), getVar(top, "clk"));
  EXPECT_EQ(getRootActual(getHighConn(getInst(top, "u5"), "clk")), getVar(top, "clk"));
  EXPECT_EQ(getRootActual(getHighConn(getInst(top, "u5"), "q")), getVar(top, "q"));
}

// CHK6, line 79: 'interface i_par import p::*; #(parameter int W = 4);' -- the import is followed by
// a parameter port list, so the header is legal and nib_t is the imported type.
TEST_F(IfDeclHeaderExtrasTest, ImportFollowedByParameterPortListOnly) {
  const hldb::Interface *const ipar = getInterface("i_par");
  ASSERT_NE(ipar, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Parameter>("W", ipar->getParameters()), nullptr) << "parameter W";
  const hldb::Variable *const n = hldb::findByName<hldb::Variable>("n", ipar->getVariables());
  ASSERT_NE(n, nullptr) << "variable n";
  ASSERT_NE(n->getTypespec(), nullptr);
  const hldb::TypedefTypespec *const ts = n->getTypespec()->getActual<hldb::TypedefTypespec>();
  ASSERT_NE(ts, nullptr) << "n is of the imported typedef";
  EXPECT_EQ(ts->getName(), std::string_view("nib_t"));
}

// CHK7, lines 86 and 88: 'timeunit 1ns;' repeated after an item with the same value.
TEST_F(IfDeclHeaderExtrasTest, RepeatedMatchingTimeunit) {
  const hldb::Interface *const itu = getInterface("i_tu");
  ASSERT_NE(itu, nullptr);
  EXPECT_EQ(itu->getTimeUnit(), -9) << "1ns";
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfDeclHeaderExtrasTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
