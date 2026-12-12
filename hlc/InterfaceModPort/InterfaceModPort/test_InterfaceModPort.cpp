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

// Tests for tests/InterfaceModPort/top.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (definitions as written, RefInstance for instances, no elaboration).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - mem_interface: 'input bit clock' (line 1): an input port without a port kind is a wire net
//     (23.2.2.3) of data type bit. A net's data type must be 4-state (6.7.1), so this is illegal, but
//     HLC does not report a diagnostic inside a parameterized definition that is never instantiated
//     (mem_interface declares setup_time and hold_time and nothing instantiates it), so only the
//     model is checked
//   - setup_time = 5ns and hold_time = 3ns: parameters with time literal values (5.8)
//   - mem_data [7:0], mem_add [1:0], mem_en, mem_rd_wr: wire nets
//   - Clocking block cb @(posedge clock) with 'default input #setup_time output #hold_time' (14.3):
//     input skew -> setup_time, output skew -> hold_time; clocking outputs mem_data, mem_add,
//     mem_en, mem_rd_wr
//   - Modport MEM: 'clocking cb' (25.5.5) -> the clocking block, and input clock; end label
//     mem_interface
//   - mem_if: input wire clk; modports system, memory, tb with each item's direction (25.5);
//     data_sys is 'ref' in system and tb
//   - memory_model: port mif of mem_if.memory; 'logic [7:0] mem [0:255]'; two always @(posedge
//     mif.clk) procedures, mif.clk -> clk of mem_if
//   - memory_ctrl: port sif of mem_if.system; enum fsm_t without a base type is int and its names
//     IDLE, WRITE, READ, DONE get the implicit values 0..3 (6.19), which follow from their order: the
//     model stores only values written in the source, so none is stored; state is of type fsm_t
//   - program test: port tif of mem_if.tb (24.3)
//   - interface_modports: 'logic clk = 0' variable; miff (mem_if) connected to clk; U_ctrl, U_model
//     and U_test connect miff in order
// Not checked:
//   - The modport-restricted access rules (e.g. memory_model writing an input), elaboration
//   - Simulation of the clock generator 'always #10 clk++'
//
// Source under test (line numbers match the .sv file):
//    1  interface mem_interface(input bit clock);
//    2
//    3     parameter setup_time = 5ns;
//    4     parameter hold_time = 3ns;
//    5
//    6     wire [7:0] mem_data;
//    7     wire [1:0] mem_add;
//    8     wire       mem_en;
//    9     wire       mem_rd_wr;
//   10
//   11     clocking cb@(posedge clock);
//   12        default input #setup_time output #hold_time;
//   13        output     mem_data;
//   14        output      mem_add;
//   15        output mem_en;
//   16        output mem_rd_wr;
//   17     endclocking:cb
//   18
//   19     modport MEM(clocking cb,input clock);
//   20
//   21  endinterface :mem_interface
//   22
//   23  //+++++++++++++++++++++++++++++++++++++++++++++++++
//   24  // Define the interface
//   25  //+++++++++++++++++++++++++++++++++++++++++++++++++
//   26  interface mem_if (input wire clk);
//   27    logic        reset;
//   28    logic        we_sys;
//   29    logic        cmd_valid_sys;
//   30    logic        ready_sys;
//   31    logic  [7:0] data_sys;
//   32    logic  [7:0] addr_sys;
//   33    logic        we_mem;
//   34    logic        ce_mem;
//   35    logic  [7:0] datao_mem;
//   36    logic  [7:0] datai_mem;
//   37    logic  [7:0] addr_mem;
//   38    //=================================================
//   39    // Modport for System interface
//   40    //=================================================
//   41    modport  system (input clk,reset,we_sys, cmd_valid_sys,
//   42                     addr_sys, datao_mem,
//   43                     output we_mem, ce_mem, addr_mem,
//   44                     datai_mem, ready_sys, ref data_sys);
//   45    //=================================================
//   46    // Modport for memory interface
//   47    //=================================================
//   48    modport  memory (input clk,reset,we_mem, ce_mem,
//   49                     addr_mem, datai_mem, output datao_mem);
//   50    //=================================================
//   51    // Modport for testbench
//   52    //=================================================
//   53    modport  tb (input clk, ready_sys,
//   54                 output reset,we_sys, cmd_valid_sys, addr_sys,
//   55                ref data_sys);
//   56
//   57  endinterface
//   58
//   59  //+++++++++++++++++++++++++++++++++++++++++++++++++
//   60  //  Memory Model
//   61  //+++++++++++++++++++++++++++++++++++++++++++++++++
//   62  module memory_model (mem_if.memory mif);
//   63  // Memory array
//   64  logic [7:0] mem [0:255];
//   65
//   66  //=================================================
//   67  // Write Logic
//   68  //=================================================
//   69  always @ (posedge mif.clk)
//   70   if (mif.ce_mem && mif.we_mem) begin
//   71     mem[mif.addr_mem] <= mif.datai_mem;
//   72   end
//   73
//   74  //=================================================
//   75  // Read Logic
//   76  //=================================================
//   77  always @ (posedge mif.clk)
//   78   if (mif.ce_mem && ~mif.we_mem)  begin
//   79     mif.datao_mem <= mem[mif.addr_mem];
//   80   end
//   81
//   82  endmodule
//   83
//   84  //+++++++++++++++++++++++++++++++++++++++++++++++++
//   85  //  Memory Controller
//   86  //+++++++++++++++++++++++++++++++++++++++++++++++++
//   87  module memory_ctrl (mem_if.system sif);
//   88
//   89  typedef  enum {IDLE,WRITE,READ,DONE} fsm_t;
//   90
//   91  fsm_t state;
//   92
//   93
//   94  endmodule
//   95
//   96  //+++++++++++++++++++++++++++++++++++++++++++++++++
//   97  // Test  program
//   98  //+++++++++++++++++++++++++++++++++++++++++++++++++
//   99  program test(mem_if.tb tif);
//  100
//  101     initial begin
//  102        tif.reset <= 1;
//  103
//  104        #10 $finish;
//  105     end
//  106
//  107  endprogram
//  108
//  109  //+++++++++++++++++++++++++++++++++++++++++++++++++
//  110  //  Testbench
//  111  //+++++++++++++++++++++++++++++++++++++++++++++++++
//  112  module interface_modports();
//  113
//  114  logic clk = 0;
//  115  always #10 clk++;
//  116  //=================================================
//  117  // Instianciate Interface and DUT
//  118  //=================================================
//  119  mem_if miff(clk);
//  120  memory_ctrl U_ctrl(miff);
//  121  memory_model U_model(miff);
//  122  test   U_test(miff);
//  123
//  124  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/array_typespec.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/clocking_block.h>
#include <hldb/clocking_io_decl.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/enum.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/event_control.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/indexed_part_select.h>
#include <hldb/indexed_range.h>
#include <hldb/int_typespec.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ports.h>
#include <hldb/process_stmt.h>
#include <hldb/program.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/tf_call.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/typespec_member.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {

class InterfaceModPortTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "InterfaceModPort.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::Package *getPackage(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Net *getNet(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Net>(name, hldb::getNets(scope));
  }

  static const hldb::Variable *getVar(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Variable>(name, hldb::getVariables(scope));
  }

  static const hldb::Parameter *getParam(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Parameter>(name, hldb::getParameters(scope));
  }

  static const hldb::Typedef *getTypedef(const hldb::Scope *scope, std::string_view name) {
    return (scope == nullptr) ? nullptr : hldb::findByName<hldb::Typedef>(name, scope->getTypedefs());
  }

  // The type a reference to a type is bound to.
  static const hldb::Typespec *getTypeOf(const hldb::RefTypespec *ref) {
    return (ref == nullptr) ? nullptr : ref->getActual();
  }

  // The type a typedef gives a name to.
  static const hldb::Typespec *getAliased(const hldb::Typedef *td) {
    return (td == nullptr) ? nullptr : getTypeOf(td->getAlias());
  }

  static const hldb::Enum *getEnum(const hldb::Typedef *td) {
    const hldb::EnumTypespec *const et = any_cast<hldb::EnumTypespec>(getAliased(td));
    return (et == nullptr) ? nullptr : et->getEnum();
  }

  static const hldb::Struct *getStruct(const hldb::Typedef *td) {
    const hldb::StructTypespec *const st = any_cast<hldb::StructTypespec>(getAliased(td));
    return (st == nullptr) ? nullptr : st->getStruct();
  }

  static const hldb::EnumConst *getEnumConst(const hldb::Enum *en, std::string_view name) {
    return (en == nullptr) ? nullptr : hldb::findByName<hldb::EnumConst>(name, en->getEnumConsts());
  }

  // Strips selects and returns what the innermost reference is bound to.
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

  // Operand 'index' of an operation (operand order is fixed by the operator).
  static const hldb::Any *getOperand(const hldb::Any *expr, size_t index) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
    if ((op == nullptr) || (op->getOperands() == nullptr) || (index >= op->getOperands()->size())) return nullptr;
    return op->getOperands()->at(index);
  }

  // Argument 'index' of a task, function or system function call (argument order is significant).
  static const hldb::Any *getCallArg(const hldb::Any *call, size_t index) {
    const hldb::TFCall *const tf = any_cast<hldb::TFCall>(call);
    if ((tf == nullptr) || (tf->getArguments() == nullptr) || (index >= tf->getArguments()->size())) return nullptr;
    return tf->getArguments()->at(index)->getHighConn();
  }

  // An operation with the given operator.
  static const hldb::Operation *getOperation(const hldb::Any *expr, int opType) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
    return ((op != nullptr) && (op->getOpType() == opType)) ? op : nullptr;
  }

  static void expectConstant(const hldb::Any *expr, std::string_view text, std::string_view what) {
    const hldb::Constant *const c = any_cast<hldb::Constant>(expr);
    ASSERT_NE(c, nullptr) << what << ": expected the literal " << text;
    EXPECT_EQ(c->getDecompile(), text) << what;
  }

  // A logic typespec with one packed range [left:right] written as literals; no range when left is empty.
  static void expectLogic(const hldb::Typespec *ts, std::string_view left, std::string_view right,
                          std::string_view what) {
    const hldb::LogicTypespec *const lt = any_cast<hldb::LogicTypespec>(ts);
    ASSERT_NE(lt, nullptr) << what << " should be logic";
    if (left.empty()) {
      EXPECT_TRUE((lt->getRanges() == nullptr) || lt->getRanges()->empty()) << what << " is 1 bit";
      return;
    }
    ASSERT_NE(lt->getRanges(), nullptr) << what;
    ASSERT_EQ(lt->getRanges()->size(), 1u) << what;
    expectConstant(lt->getRanges()->at(0)->getLeftExpr(), left, what);
    expectConstant(lt->getRanges()->at(0)->getRightExpr(), right, what);
  }

  // The int typespec of 'int' (signed) or 'int unsigned'.
  static void expectInt(const hldb::Typespec *ts, bool isSigned, std::string_view what) {
    const hldb::IntTypespec *const it = any_cast<hldb::IntTypespec>(ts);
    ASSERT_NE(it, nullptr) << what << " should be int";
    EXPECT_EQ(it->getSigned(), isSigned) << what;
  }

  // The statements of a begin-end block or a generate region; for a generate block, its nested generate
  // constructs (vpiGenStmt; IEEE 1800-2023 Sec 37.85 lists its other items by kind).
  static const hldb::AnyCollection *getBlockItems(const hldb::Any *block) {
    if (const hldb::Begin *const b = any_cast<hldb::Begin>(block)) return b->getStmts();
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(block)) return g->getGenStmts();
    if (const hldb::GenRegion *const r = any_cast<hldb::GenRegion>(block)) return r->getStmts();
    return nullptr;
  }

  // Every generate statement of type T among 'items', looking through generate regions.
  template <typename T>
  static std::vector<const T *> findGenerates(const hldb::AnyCollection *items) {
    std::vector<const T *> out;
    if (items == nullptr) return out;
    for (const hldb::Any *const item : *items) {
      if (const T *const t = any_cast<T>(item)) {
        out.emplace_back(t);
      } else if (item->getAnyType() == hldb::AnyType::GenRegion) {
        for (const T *const t : findGenerates<T>(getBlockItems(item))) out.emplace_back(t);
      }
    }
    return out;
  }

  // Every instance found in 'item', including nested blocks and generate constructs.
  static void collectInstances(const hldb::Any *item, std::vector<const hldb::RefInstance *> *out) {
    if (item == nullptr) return;
    if (const hldb::RefInstance *const ri = any_cast<hldb::RefInstance>(item)) {
      out->emplace_back(ri);
      return;
    }
    if (const hldb::GenIfElse *const g = any_cast<hldb::GenIfElse>(item)) {
      collectInstances(g->getStmt(), out);
      collectInstances(g->getElseStmt(), out);
      return;
    }
    if (const hldb::GenIf *const g = any_cast<hldb::GenIf>(item)) {
      collectInstances(g->getStmt(), out);
      return;
    }
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(item)) {
      if (g->getRefInstances() != nullptr) {
        for (const hldb::RefInstance *const ri : *g->getRefInstances()) out->emplace_back(ri);
      }
    }
    if (const hldb::AnyCollection *const items = getBlockItems(item)) {
      for (const hldb::Any *const i : *items) collectInstances(i, out);
    }
  }

  // Name of the module an instance refers to.
  static std::string_view getInstDefName(const hldb::RefInstance *inst) {
    if ((inst == nullptr) || (inst->getTypespec() == nullptr)) return {};
    return hldb::getDefName(inst->getTypespec()->getActual());
  }

  // The import declaration of 'pkg' in a scope (26.3): item is the imported name, or "*" for a wildcard.
  static const hldb::PackageImport *getImport(const hldb::Scope *scope, std::string_view pkg) {
    return (scope == nullptr) ? nullptr : hldb::findByName<hldb::PackageImport>(pkg, scope->getPackageImports());
  }

  static const hldb::Interface *getInterface(std::string_view name) {
    return hldb::findByDefName<hldb::Interface>(name, m_design->getAllInterfaces());
  }

  static const hldb::Port *getPort(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Port>(name, hldb::getPorts(scope));
  }

  static const hldb::Modport *getModport(const hldb::Interface *itf, std::string_view name) {
    return (itf == nullptr) ? nullptr : hldb::findByName<hldb::Modport>(name, itf->getModports());
  }

  template <typename T>
  static const hldb::RefInstance *getRefInst(const T *scope, std::string_view name) {
    return (scope == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, scope->getRefInstances());
  }

  // The parameter value assignment 'name' of an instance (23.10).
  static const hldb::ParamAssign *getParamAssign(const hldb::RefInstance *inst, std::string_view name) {
    if ((inst == nullptr) || (inst->getTypespec() == nullptr)) return nullptr;
    return hldb::findByName<hldb::ParamAssign>(name, hldb::getParamAssigns(inst->getTypespec()->getActual()));
  }

  // The continuous assignment number 'index' of a module or interface.
  template <typename T>
  static const hldb::ContAssign *getContAssign(const T *scope, size_t index) {
    if ((scope == nullptr) || (scope->getContAssigns() == nullptr) || (index >= scope->getContAssigns()->size())) {
      return nullptr;
    }
    return scope->getContAssigns()->at(index);
  }

  // The continuous assignments directly inside a generate block.
  static std::vector<const hldb::ContAssign *> getBlockAssigns(const hldb::Any *block) {
    std::vector<const hldb::ContAssign *> out;
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(block)) {
      if (g->getContAssigns() != nullptr) {
        for (const hldb::ContAssign *const ca : *g->getContAssigns()) out.emplace_back(ca);
      }
      return out;
    }
    if (const hldb::AnyCollection *const items = getBlockItems(block)) {
      for (const hldb::Any *const item : *items) {
        if (const hldb::ContAssign *const ca = any_cast<hldb::ContAssign>(item)) out.emplace_back(ca);
      }
    }
    return out;
  }

  // A bit-select whose prefix names 'target', with the result's index expression.
  static const hldb::BitSelect *getBitSelectOf(const hldb::Any *expr, const hldb::Any *target) {
    const hldb::BitSelect *const bs = any_cast<hldb::BitSelect>(expr);
    if ((bs == nullptr) || (getRootActual(bs) != target)) return nullptr;
    return bs;
  }

  // An indexed part-select whose prefix names 'target' and whose direction is 'kind' (vpiPosIndexed or
  // vpiNegIndexed).
  static const hldb::IndexedRange *getIndexedRangeOf(const hldb::Any *expr, const hldb::Any *target, int kind) {
    const hldb::IndexedPartSelect *const ps = any_cast<hldb::IndexedPartSelect>(expr);
    if ((ps == nullptr) || (ps->getRange() == nullptr)) return nullptr;
    if ((target != nullptr) && (getRootActual(ps) != target)) return nullptr;
    if (ps->getRange()->getIndexedPartSelectType() != kind) return nullptr;
    return ps->getRange();
  }

  // Numeric value of an integer literal.
  static bool getUnsignedValue(const hldb::Any *expr, uint64_t *value) {
    const hldb::Constant *const c = any_cast<hldb::Constant>(expr);
    if ((c == nullptr) || c->getValue().empty()) return false;
    int base = 10;
    switch (c->getConstType()) {
      case vpiBinaryConst: base = 2; break;
      case vpiOctConst: base = 8; break;
      case vpiHexConst: base = 16; break;
      case vpiDecConst:
      case vpiIntConst:
      case vpiUIntConst: base = 10; break;
      default: return false;
    }
    const std::string text(c->getValue());
    if (text.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) return false;
    *value = std::stoull(text, nullptr, base);
    return true;
  }

  // True when an error (fatal, syntax or error severity) is reported at source line 'line'. Used only where
  // HLC has no specific event for the rule the line breaks.
  static bool errorOnLine(uint32_t line) {
    const std::string at = ":" + std::to_string(line) + ":";
    for (const hldb::Event &e : m_session->getEventListener()->getEvents()) {
      const hldb::EventDefinition *const def = e.getDefinition();
      if ((def == nullptr) || (def->m_severity > hldb::EventSeverity::Error)) continue;
      const std::vector<std::string> text = hldb::renderEvent(e);
      if (!text.empty() && (text.front().find(at) != std::string::npos)) return true;
    }
    return false;
  }
};

// interface mem_interface(input bit clock);  -- a wire net of the 2-state type bit (illegal, 6.7.1). The
// diagnostic is not checked: mem_interface is a parameterized definition nobody instantiates.
TEST_F(InterfaceModPortTest, BitInputPortIsWireNet) {
  const hldb::Interface *const itf = getInterface("mem_interface");
  ASSERT_NE(itf, nullptr) << "mem_interface";
  const hldb::Port *const port = getPort(itf, "clock");
  ASSERT_NE(port, nullptr) << "clock";
  EXPECT_EQ(port->getDirection(), vpiInput);
  const hldb::Net *const clock = getNet(itf, "clock");
  ASSERT_NE(clock, nullptr) << "an input without a port kind is a net (23.2.2.3)";
  EXPECT_EQ(clock->getNetType(), vpiWire) << "default net type";
  const hldb::Typespec *const ts = getTypeOf(clock->getTypespec());
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getAnyType(), hldb::AnyType::BitTypespec) << "data type bit";
}

// parameter setup_time = 5ns; parameter hold_time = 3ns; wire [7:0] mem_data; ...
TEST_F(InterfaceModPortTest, TimeParametersAndWires) {
  const hldb::Interface *const itf = getInterface("mem_interface");
  ASSERT_NE(itf, nullptr) << "mem_interface";
  EXPECT_EQ(itf->getEndLabel(), std::string_view("mem_interface")) << "end label";
  ASSERT_NE(getParam(itf, "setup_time"), nullptr);
  expectConstant(getParam(itf, "setup_time")->getExpr(), "5ns", "setup_time");
  ASSERT_NE(getParam(itf, "hold_time"), nullptr);
  expectConstant(getParam(itf, "hold_time")->getExpr(), "3ns", "hold_time");
  const std::pair<const char *, const char *> wires[] = {
      {"mem_data", "7"}, {"mem_add", "1"}, {"mem_en", ""}, {"mem_rd_wr", ""}};
  for (const std::pair<const char *, const char *> &w : wires) {
    const hldb::Net *const n = getNet(itf, w.first);
    ASSERT_NE(n, nullptr) << w.first;
    EXPECT_EQ(n->getNetType(), vpiWire) << w.first;
    expectLogic(getTypeOf(n->getTypespec()), w.second, *w.second ? "0" : "", w.first);
  }
}

// clocking cb@(posedge clock); default input #setup_time output #hold_time; output ...; endclocking:cb
TEST_F(InterfaceModPortTest, ClockingBlockWithSkews) {
  const hldb::Interface *const itf = getInterface("mem_interface");
  ASSERT_NE(itf, nullptr);
  ASSERT_NE(itf->getClockingBlocks(), nullptr);
  ASSERT_EQ(itf->getClockingBlocks()->size(), 1u);
  const hldb::ClockingBlock *const cb = itf->getClockingBlocks()->at(0);
  EXPECT_EQ(cb->getName(), std::string_view("cb"));
  ASSERT_NE(cb->getInputSkew(), nullptr) << "default input skew";
  EXPECT_EQ(getRootActual(cb->getInputSkew()->getDelay()), getParam(itf, "setup_time"));
  ASSERT_NE(cb->getOutputSkew(), nullptr) << "default output skew";
  EXPECT_EQ(getRootActual(cb->getOutputSkew()->getDelay()), getParam(itf, "hold_time"));
  ASSERT_NE(cb->getClockingEvent(), nullptr);
  const hldb::Operation *const edge = getOperation(cb->getClockingEvent()->getCondition(), vpiPosedgeOp);
  ASSERT_NE(edge, nullptr) << "posedge clock";
  EXPECT_EQ(getRootActual(getOperand(edge, 0)), getNet(itf, "clock"));
  const char *const outs[] = {"mem_data", "mem_add", "mem_en", "mem_rd_wr"};
  ASSERT_NE(cb->getClockingIODecls(), nullptr);
  ASSERT_EQ(cb->getClockingIODecls()->size(), 4u);
  for (size_t i = 0; i < 4; ++i) {
    EXPECT_EQ(cb->getClockingIODecls()->at(i)->getName(), std::string_view(outs[i]));
    EXPECT_EQ(cb->getClockingIODecls()->at(i)->getDirection(), vpiOutput) << outs[i];
  }
}

// modport MEM(clocking cb, input clock);
TEST_F(InterfaceModPortTest, ModportWithClockingBlock) {
  const hldb::Interface *const itf = getInterface("mem_interface");
  ASSERT_NE(itf, nullptr);
  const hldb::Modport *const mp = getModport(itf, "MEM");
  ASSERT_NE(mp, nullptr) << "MEM";
  ASSERT_NE(mp->getIODecls(), nullptr);
  ASSERT_EQ(mp->getIODecls()->size(), 2u);
  EXPECT_EQ(mp->getIODecls()->at(0)->getName(), std::string_view("cb"));
  const hldb::Any *const cb = getRootActual(mp->getIODecls()->at(0)->getExpr());
  ASSERT_NE(cb, nullptr);
  EXPECT_EQ(cb->getAnyType(), hldb::AnyType::ClockingBlock) << "clocking cb -> the clocking block";
  EXPECT_EQ(mp->getIODecls()->at(1)->getName(), std::string_view("clock"));
  EXPECT_EQ(mp->getIODecls()->at(1)->getDirection(), vpiInput);
  EXPECT_EQ(getRootActual(mp->getIODecls()->at(1)->getExpr()), getNet(itf, "clock"));
}

// modport system (...), memory (...), tb (...);
TEST_F(InterfaceModPortTest, ModportDirections) {
  const hldb::Interface *const itf = getInterface("mem_if");
  ASSERT_NE(itf, nullptr) << "mem_if";
  ASSERT_NE(getNet(itf, "clk"), nullptr) << "input wire clk is a net";
  struct Item {
    const char *m_name;
    int m_dir;
  };
  const std::vector<Item> system = {{"clk", vpiInput},           {"reset", vpiInput},      {"we_sys", vpiInput},
                                    {"cmd_valid_sys", vpiInput}, {"addr_sys", vpiInput},   {"datao_mem", vpiInput},
                                    {"we_mem", vpiOutput},       {"ce_mem", vpiOutput},    {"addr_mem", vpiOutput},
                                    {"datai_mem", vpiOutput},    {"ready_sys", vpiOutput}, {"data_sys", vpiRef}};
  const std::vector<Item> memory = {{"clk", vpiInput},       {"reset", vpiInput},    {"we_mem", vpiInput},
                                    {"ce_mem", vpiInput},    {"addr_mem", vpiInput}, {"datai_mem", vpiInput},
                                    {"datao_mem", vpiOutput}};
  const std::vector<Item> tb = {{"clk", vpiInput},     {"ready_sys", vpiInput},      {"reset", vpiOutput},
                                {"we_sys", vpiOutput}, {"cmd_valid_sys", vpiOutput}, {"addr_sys", vpiOutput},
                                {"data_sys", vpiRef}};
  const std::pair<const char *, const std::vector<Item> *> modports[] = {
      {"system", &system}, {"memory", &memory}, {"tb", &tb}};
  for (const std::pair<const char *, const std::vector<Item> *> &m : modports) {
    const hldb::Modport *const mp = getModport(itf, m.first);
    ASSERT_NE(mp, nullptr) << m.first;
    ASSERT_NE(mp->getIODecls(), nullptr) << m.first;
    ASSERT_EQ(mp->getIODecls()->size(), m.second->size()) << m.first;
    for (size_t i = 0; i < m.second->size(); ++i) {
      const hldb::IODecl *const io = mp->getIODecls()->at(i);
      const Item &want = m.second->at(i);
      EXPECT_EQ(io->getName(), std::string_view(want.m_name)) << m.first << " " << i;
      EXPECT_EQ(io->getDirection(), want.m_dir) << m.first << "." << want.m_name;
      const hldb::Any *const target = (std::string_view(want.m_name) == "clk")
                                          ? static_cast<const hldb::Any *>(getNet(itf, "clk"))
                                          : static_cast<const hldb::Any *>(getVar(itf, want.m_name));
      EXPECT_EQ(getRootActual(io->getExpr()), target) << m.first << "." << want.m_name;
    }
  }
}

// module memory_model (mem_if.memory mif); logic [7:0] mem [0:255]; always @ (posedge mif.clk) ...
TEST_F(InterfaceModPortTest, MemoryModel) {
  const hldb::Module *const m = getModule("memory_model");
  ASSERT_NE(m, nullptr) << "memory_model";
  const hldb::Port *const p = getPort(m, "mif");
  ASSERT_NE(p, nullptr);
  const hldb::InterfaceTypespec *const ts = any_cast<hldb::InterfaceTypespec>(getTypeOf(p->getTypespec()));
  ASSERT_NE(ts, nullptr) << "interface port";
  EXPECT_EQ(ts->getInterface(), getInterface("mem_if"));
  EXPECT_EQ(ts->getModport(), getModport(getInterface("mem_if"), "memory"));
  const hldb::Variable *const mem = getVar(m, "mem");
  ASSERT_NE(mem, nullptr) << "mem";
  const hldb::ArrayTypespec *const arr = any_cast<hldb::ArrayTypespec>(getTypeOf(mem->getTypespec()));
  ASSERT_NE(arr, nullptr) << "unpacked array";
  ASSERT_NE(arr->getRange(), nullptr);
  expectConstant(arr->getRange()->getLeftExpr(), "0", "mem left");
  expectConstant(arr->getRange()->getRightExpr(), "255", "mem right");
  expectLogic(getTypeOf(arr->getElemTypespec()), "7", "0", "mem element");
  ASSERT_NE(m->getProcesses(), nullptr);
  ASSERT_EQ(m->getProcesses()->size(), 2u) << "two always procedures";
  for (const hldb::Process *const proc : *m->getProcesses()) {
    EXPECT_EQ(proc->getAnyType(), hldb::AnyType::Always);
    const hldb::EventControl *const ec = any_cast<hldb::EventControl>(proc->getStmt());
    ASSERT_NE(ec, nullptr) << "@(posedge mif.clk)";
    const hldb::Operation *const edge = getOperation(ec->getCondition(), vpiPosedgeOp);
    ASSERT_NE(edge, nullptr);
    EXPECT_EQ(getRootActual(getOperand(edge, 0)), getNet(getInterface("mem_if"), "clk")) << "mif.clk -> clk";
    EXPECT_EQ(ec->getStmt()->getAnyType(), hldb::AnyType::IfStmt) << "if without else";
  }
}

// module memory_ctrl (mem_if.system sif); typedef enum {IDLE,WRITE,READ,DONE} fsm_t; fsm_t state;
TEST_F(InterfaceModPortTest, MemoryCtrlEnum) {
  const hldb::Module *const m = getModule("memory_ctrl");
  ASSERT_NE(m, nullptr) << "memory_ctrl";
  const hldb::InterfaceTypespec *const ts =
      any_cast<hldb::InterfaceTypespec>(getTypeOf(getPort(m, "sif")->getTypespec()));
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getModport(), getModport(getInterface("mem_if"), "system"));
  const hldb::Enum *const en = getEnum(getTypedef(m, "fsm_t"));
  ASSERT_NE(en, nullptr) << "fsm_t";
  // 6.19: 'In the absence of a data type declaration, the default data type shall be int.'
  expectInt(getTypeOf(en->getBaseTypespec()), true, "default base type int");
  const char *const names[] = {"IDLE", "WRITE", "READ", "DONE"};
  ASSERT_NE(en->getEnumConsts(), nullptr);
  ASSERT_EQ(en->getEnumConsts()->size(), 4u);
  // The values 0..3 are implicit (6.19): they follow from the order of the names, and only a value
  // written in the source is stored.
  for (size_t i = 0; i < 4; ++i) {
    EXPECT_EQ(en->getEnumConsts()->at(i)->getName(), std::string_view(names[i]));
    EXPECT_EQ(en->getEnumConsts()->at(i)->getValue(), nullptr) << names[i] << " = " << i << " is implicit";
  }
  const hldb::Variable *const state = getVar(m, "state");
  ASSERT_NE(state, nullptr) << "state";
  const hldb::TypedefTypespec *const st = any_cast<hldb::TypedefTypespec>(getTypeOf(state->getTypespec()));
  ASSERT_NE(st, nullptr);
  EXPECT_EQ(st->getTypedef(), getTypedef(m, "fsm_t"));
}

// program test(mem_if.tb tif);
TEST_F(InterfaceModPortTest, ProgramPort) {
  const hldb::Program *const prog = hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  ASSERT_NE(prog, nullptr) << "program test";
  const hldb::Port *const p = getPort(prog, "tif");
  ASSERT_NE(p, nullptr);
  const hldb::InterfaceTypespec *const ts = any_cast<hldb::InterfaceTypespec>(getTypeOf(p->getTypespec()));
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getModport(), getModport(getInterface("mem_if"), "tb"));
}

// logic clk = 0; mem_if miff(clk); memory_ctrl U_ctrl(miff); memory_model U_model(miff); test U_test(miff);
TEST_F(InterfaceModPortTest, TestbenchInstances) {
  const hldb::Module *const tb = getModule("interface_modports");
  ASSERT_NE(tb, nullptr) << "interface_modports";
  const hldb::Variable *const clk = getVar(tb, "clk");
  ASSERT_NE(clk, nullptr) << "clk";
  expectConstant(clk->getExpr(), "0", "initial value");
  const hldb::RefInstance *const miff = getRefInst(tb, "miff");
  ASSERT_NE(miff, nullptr) << "miff";
  EXPECT_EQ(getInstDefName(miff), std::string_view("mem_if"));
  ASSERT_NE(miff->getArguments(), nullptr);
  ASSERT_EQ(miff->getArguments()->size(), 1u);
  EXPECT_EQ(getRootActual(miff->getArguments()->at(0)->getHighConn()), clk);
  const std::pair<const char *, const char *> users[] = {
      {"U_ctrl", "memory_ctrl"}, {"U_model", "memory_model"}, {"U_test", "test"}};
  for (const std::pair<const char *, const char *> &u : users) {
    const hldb::RefInstance *const inst = getRefInst(tb, u.first);
    ASSERT_NE(inst, nullptr) << u.first;
    EXPECT_EQ(getInstDefName(inst), std::string_view(u.second)) << u.first;
    ASSERT_NE(inst->getArguments(), nullptr) << u.first;
    ASSERT_EQ(inst->getArguments()->size(), 1u) << u.first;
    EXPECT_FALSE(inst->getArguments()->at(0)->getConnByName()) << u.first;
    EXPECT_EQ(getRootActual(inst->getArguments()->at(0)->getHighConn()), miff) << u.first << "(miff)";
  }
}

// HLC warns on every program block that programs are discouraged in favor of UVM; the warning
// names the program at its declaration.
TEST_F(InterfaceModPortTest, ProgramUsageWarning) {
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, "test", 99, 9), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
