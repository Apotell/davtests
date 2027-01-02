// IEEE 1800-2017 Section 19 - Covergroup declarations inside a module.
// Exercises key covergroup grammar forms to validate HLC's covergroup model:
//   1. cg_basic   : coverpoints with all bin keyword types + cross coverage.
//                   coverage_option items interleaved with cover_points to
//                   verify the stmt ordered collection preserves source order.
//                   cp_addr includes a bin using ASSIGN_OP expression to
//                   exercise cover_bin.value (single-value bin form).
//                   cx_op_addr   : 2-way cross (minimal cross_item_list).
//                   cx_three_way : 3-way cross (cross_item_list with 3 items)
//                                  exercises the repeating cross_item rule.
//   2. cg_clocked : covergroup with @(posedge clk) sampling event and
//                   type_option (option_type = 1).

module covergroup_dut (
  input logic       clk,
  input logic [3:0] addr,
  input logic [1:0] op,
  input logic       valid
);

  // -----------------------------------------------------------------
  // 1. Covergroup with no sampling event (manually sampled).
  //
  // stmt collection order (indices 0..6):
  //   [0] coverage_option  option.per_instance
  //   [1] cover_point      cp_op
  //   [2] coverage_option  option.comment      (interleaved option)
  //   [3] cover_point      cp_addr
  //   [4] cover_point      cp_valid
  //   [5] cover_cross      cx_op_addr   (2 cross_items)
  //   [6] cover_cross      cx_three_way (3 cross_items)
  // -----------------------------------------------------------------
  covergroup cg_basic;
    option.per_instance = 1;          // stmt[0]: coverage_option (option_type=0)

    cp_op : coverpoint op {           // stmt[1]: cover_point
      bins         rd      = {2'b00};
      bins         wr      = {2'b01};
      wildcard bins any_rd = {2'b?0};
      illegal_bins  ill_op = {2'b11};
      ignore_bins   ign_op = {2'b10};
      bins          other  = default;
    }

    option.comment = "addr coverage"; // stmt[2]: coverage_option between points

    cp_addr : coverpoint addr {       // stmt[3]: cover_point
      bins lo    = {[4'h0:4'h7]};
      bins hi    = {[4'h8:4'hF]};
      bins exact = 4'hA;              // ASSIGN_OP expression: cover_bin.value
    }

    // A 1-bit coverpoint; enables the 3-way cross below.
    cp_valid : coverpoint valid {     // stmt[4]: cover_point
      bins inactive = {1'b0};
      bins active   = {1'b1};
    }

    // 2-way cross: cross_item_list = cp_op COMMA cp_addr (minimum 2 items).
    cx_op_addr : cross cp_op, cp_addr; // stmt[5]: cover_cross

    // 3-way cross: cross_item_list = cp_op COMMA cp_addr COMMA cp_valid.
    // Exercises the repeating (COMMA cross_item)* part of the grammar rule.
    cx_three_way : cross cp_op, cp_addr, cp_valid; // stmt[6]: cover_cross

  endgroup : cg_basic

  // -----------------------------------------------------------------
  // 2. Covergroup with @(posedge clk) sampling event.
  //    Uses type_option (option_type = 1).
  // -----------------------------------------------------------------
  covergroup cg_clocked @(posedge clk);
    type_option.merge_instances = 1;  // coverage_option (option_type=1)

    cp_state : coverpoint op {
      bins idle = {2'b00};
      bins busy = {2'b01};
    }
  endgroup : cg_clocked

  cg_basic   cg_b_inst;
  cg_clocked cg_c_inst;

endmodule : covergroup_dut

module top;
	logic     clk;
	bit [7:0] v_a, v_b;
	covergroup cg @(posedge clk);
	a: coverpoint v_a
	{
		bins a1 = { [0:63] };
		option.weight = 2;        // option between a1 and a2
		bins a2 = { [64:127] };
		bins a3 = { [128:191] };
		option.at_least = 1;      // option between a3 and a4
		bins a4 = { [192:255] };
	}
	b: coverpoint v_b
	{
		option.weight = 1;        // option before first bin
		bins b1 = {0};
		bins b2 = { [1:84] };
		option.auto_bin_max = 8;  // option in the middle
		bins b3 = { [85:169] };
		bins b4 = { [170:255] };
	}
	c : cross a, b
	{
		bins c1 = ! binsof(a) intersect {[100:200]};// 4 cross products
		bins c2 = binsof(a.a2) || binsof(b.b2);// 7 cross products
		bins c3 = binsof(a.a1) && binsof(b.b4);// 1 cross product
	}
	endgroup
endmodule

// -----------------------------------------------------------------
// module cg_extra
//   Exercises grammar forms not covered by module covergroup_dut:
//     cg_params   : tf_port_item_list + clocking_event (parameters)
//     cg_typed    : typed coverpoint (data_type id COLON coverpoint)
//     cg_iff      : IFF on coverpoint, IFF on cross,
//                   unlabeled coverpoint, unlabeled cross
//     cg_bins     : transition bins, array bins [N], default bins,
//                   default sequence bins, WITH filter on bins,
//                   per-bin IFF, coverage_option inside bins body
//     cg_sampled  : WITH FUNCTION SAMPLE coverage_event
// -----------------------------------------------------------------
module cg_extra (
  input logic       clk,
  input logic       en,
  input logic [3:0] addr,
  input logic [1:0] op
);

  // cg_params: covergroup with parameter list + @(posedge clk) event
  covergroup cg_params(input int lo = 0, input int hi = 15) @(posedge clk);
    cp_pp : coverpoint addr {
      bins all = {[4'h0:4'hF]};
      bins above_lo = {[4'h0:4'hF]} with (item > lo); // covergroup formal in a bin
    }
  endgroup : cg_params

  // cg_typed: data_type_or_implicit id COLON COVERPOINT (typed coverpoint)
  covergroup cg_typed;
    logic [3:0] cp_typed : coverpoint addr {
      bins lo = {[4'h0:4'h7]};
    }
  endgroup : cg_typed

  // cg_iff: IFF on coverpoint, IFF on cross, unlabeled coverpoint, unlabeled cross
  covergroup cg_iff;
    cp_guarded : coverpoint addr iff (en) {
      bins lo = {[4'h0:4'h7]};
      bins hi = {[4'h8:4'hF]};
    }
    cp_op2 : coverpoint op {
      bins rd = {2'b00};
      bins wr = {2'b01};
    }
    coverpoint en;                               // unlabeled coverpoint, SEMICOLON body
    cx_iff : cross cp_guarded, cp_op2 iff (en); // cross with IFF guard
    cross cp_guarded, cp_op2;                   // unlabeled cross, SEMICOLON body
  endgroup : cg_iff

  // cg_bins: transition bins, array bins [N], default, default sequence,
  //          WITH filter, per-bin IFF, coverage_option in bins body
  covergroup cg_bins;
    cp_trans : coverpoint op {
      bins rd_to_wr = (2'b00 => 2'b01);     // transition bins
    }
    cp_arr : coverpoint addr {
      bins quarters[4] = {[4'h0:4'hF]};     // array bins with count
    }
    cp_def : coverpoint op {
      bins other   = default;                // default bins
      bins def_seq = default sequence;       // default sequence bins
    }
    cp_with : coverpoint addr {
      bins hi_half = {[4'h0:4'hF]} with (item > 7); // WITH filter
    }
    cp_bin_iff : coverpoint op {
      bins rd = {2'b00} iff (en);            // per-bin IFF guard
    }
    cp_opt_body : coverpoint addr {
      option.auto_bin_max = 8;               // coverage_option inside bins body
      bins lo = {[4'h0:4'h7]};
    }
  endgroup : cg_bins

  // cg_sampled: WITH FUNCTION SAMPLE coverage_event; the formals of sample are
  // used in coverpoint and cross expressions, guards and bins (19.8.1)
  covergroup cg_sampled with function sample(
      input logic [3:0] v_a, input logic [1:0] v_o);
    cp_sa : coverpoint v_a {
      bins lo = {[4'h0:4'h7]};
      bins hi = {[4'h8:4'hF]} iff (v_o);      // bin guard
    }
    cp_so : coverpoint v_o iff (v_a);         // coverpoint guard
    cx_s : cross cp_sa, v_o iff (v_o);        // cross item and cross guard
  endgroup : cg_sampled

  cg_params  cg_p_inst;
  cg_typed   cg_typed_inst;
  cg_iff     cg_iff_inst;
  cg_bins    cg_bins_inst;
  cg_sampled cg_s_inst;
endmodule : cg_extra

// -----------------------------------------------------------------
// IEEE 1800-2023 19.3: a covergroup can be defined in a package, module,
// program, interface, checker or class.
// -----------------------------------------------------------------
package scope_pkg;
  covergroup cg_in_package(ref int v);
    cp_package : coverpoint v;
  endgroup
endpackage

interface scope_intf(input logic clk);
  logic [3:0] a_intf;
  covergroup cg_in_interface @(posedge clk);
    cp_interface : coverpoint a_intf;
  endgroup
  cg_in_interface inst_intf = new;
endinterface

program scope_prog(input logic clk);
  logic [3:0] a_prog;
  covergroup cg_in_program @(posedge clk);
    cp_program : coverpoint a_prog;
  endgroup
  cg_in_program inst_prog = new;
endprogram

checker scope_chk(logic clk, logic [3:0] a_chk);
  covergroup cg_in_checker @(posedge clk);
    cp_checker : coverpoint a_chk;
  endgroup
  cg_in_checker inst_chk = new();
endchecker

class scope_class;
  bit [3:0] a_class;
  covergroup cg_in_class;
    cp_class : coverpoint a_class;
  endgroup
endclass

module scope_mod(input logic clk);
  int v_mod;
  logic [3:0] a_mod;
  covergroup cg_in_module @(posedge clk);
    cp_module : coverpoint a_mod;
  endgroup
  cg_in_module inst_mod = new;
  scope_pkg::cg_in_package inst_pkg = new(v_mod);
endmodule

// -----------------------------------------------------------------
// IEEE 1800-2023 19.3: formal arguments, and what a coverage point covers.
// -----------------------------------------------------------------
module cg_formals;
  int v_f, w_f;
  logic ck_f;

  covergroup cg_defaulted(int lo, int hi = 10);
    cp_range : coverpoint v_f { bins b = {[lo:hi]}; }
  endgroup
  cg_defaulted inst_omitted = new(1);      // hi takes its default
  cg_defaulted inst_all = new(2, 20);

  covergroup cg_event_formal(ref logic ck) @(posedge ck);
    cp_ev : coverpoint v_f;
  endgroup
  cg_event_formal inst_event = new(ck_f);

  covergroup cg_expressions;
    cp_var : coverpoint v_f;
    cp_sum : coverpoint v_f + w_f;
    cp_part : coverpoint w_f[7:4];
    cp_cat : coverpoint {ck_f, v_f[0]};
  endgroup
endmodule

// -----------------------------------------------------------------
// IEEE 1800-2023 19.4: an embedded covergroup covers the protected and local
// properties of its class, which keep their visibility.
// -----------------------------------------------------------------
class hidden_class;
  local bit [3:0] m_local;
  protected bit [3:0] m_protected;
  local bit m_guard;
  covergroup cg_hidden;
    cp_local : coverpoint m_local iff (m_guard);
    cp_protected : coverpoint m_protected;
    cx_hidden : cross m_local, m_protected;
  endgroup
endclass

// -----------------------------------------------------------------
// IEEE 1800-2023 19.4: a class with two covergroups, each created in new()
// through the instance variable that its declaration implies.
// -----------------------------------------------------------------
class two_class;
  logic [3:0] m_x;
  bit m_z;
  bit m_clk, m_e;
  covergroup cv1 @(posedge m_clk);
    cp_x : coverpoint m_x;
  endgroup
  covergroup cv2 @(posedge m_e);
    cp_z : coverpoint m_z;
  endgroup
  function new();
    cv1 = new;
    cv2 = new;
  endfunction
endclass

// -----------------------------------------------------------------
// IEEE 1800-2023 19.5: coverpoint expressions and data types.
// -----------------------------------------------------------------
interface point_intf;
  logic [3:0] vif_sig;
endinterface

module point_mod(input logic clk);
  virtual point_intf vif;
  bit [7:0] v_cb, v_wide;
  real r_pt;
  clocking cb_pt @(posedge clk);
    input v_cb;
  endclocking

  covergroup cg_points @(posedge clk);
    cp_vif : coverpoint vif.vif_sig;
    cp_cb : coverpoint cb_pt.v_cb;
    bit [3:0] cp_bit : coverpoint v_wide;
    signed [3:0] cp_implicit : coverpoint v_wide;
    real cp_real : coverpoint r_pt { bins z = {[0.0:1.0]}; }
  endgroup
endmodule

// -----------------------------------------------------------------
// IEEE 1800-2023 19.5: an instance constant in a bin; its initializer
// comes before the constructor call of the covergroup.
// -----------------------------------------------------------------
class constant_class;
  const int m_lim;
  bit [3:0] m_a;
  covergroup cg_const;
    cp_const : coverpoint m_a { bins b = {[0:m_lim]}; }
  endgroup
  function new();
    m_lim = 5;
    cg_const = new;
  endfunction
endclass

// -----------------------------------------------------------------
// IEEE 1800-2023 19.5.1 to 19.5.6: bins for values and transitions.
// -----------------------------------------------------------------
module bins_mod(input logic clk);
  bit [9:0] v_bins;
  logic [3:0] v_four;

  covergroup cg_values @(posedge clk);
    cp_values : coverpoint v_bins {
      bins upper = {[1000:$]};
      bins lower = {[$:5]};
      bins repeated[] = {200, 201, 201};
    }
    cp_own : coverpoint v_bins {
      bins own[] = cp_own with (item > 1);
    }
  endgroup

  covergroup cg_sets(int q_set[$], int f_set[3]) @(posedge clk);
    cp_sets : coverpoint v_bins {
      bins from_queue[] = q_set;
      bins from_array = f_set;
    }
  endgroup

  covergroup cg_transitions @(posedge clk);
    cp_steps : coverpoint v_four {
      bins steps = (1 => 2 => 3);
    }
  endgroup

  covergroup cg_wildcards @(posedge clk);
    cp_wild : coverpoint v_four {
      wildcard bins wild_value = {4'b11??};
      wildcard bins wild_steps = (4'b000x => 4'b001x);
      bins exact_value = {4'b10xz};
      bins exact_steps = (4'b00x0 => 4'b0001);
    }
  endgroup

  covergroup cg_excluded @(posedge clk);
    cp_excluded : coverpoint v_four {
      ignore_bins ignored_values = {7, 8};
      ignore_bins ignored_steps = (1 => 3 => 5);
      illegal_bins illegal_values = {9, 10};
      illegal_bins illegal_steps = (4 => 6);
    }
  endgroup
endmodule

// -----------------------------------------------------------------
// IEEE 1800-2023 19.6: cross coverage.
// -----------------------------------------------------------------
module cross_mod(input logic clk);
  bit [3:0] v_int;
  real v_real;

  covergroup cg_real_cross @(posedge clk);
    cp_int : coverpoint v_int;
    cp_real : coverpoint v_real {
      bins low = {[0.0:1.0]};
    }
    cx_real : cross cp_int, cp_real;
  endgroup

  covergroup cg_function_cross(int limit) @(posedge clk);
    cp_first : coverpoint v_int;
    cx_function : cross cp_first, v_int {
      function int next_value(int value);
        return value + 1;
      endfunction
      bins chosen = binsof(cp_first) intersect {next_value(limit)};
    }
  endgroup
endmodule

// -----------------------------------------------------------------
// IEEE 1800-2023 19.6.1 to 19.6.3: bins of a cross.
// -----------------------------------------------------------------
module cross_bins_mod(input logic clk);
  bit [3:0] v_a, v_b;

  covergroup cg_select @(posedge clk);
    cp_a : coverpoint v_a;
    cp_b : coverpoint v_b;
    cx_select : cross cp_a, cp_b {
      bins in_values = binsof(cp_a) intersect {[1:2], 5};
      bins not_in_values = ! binsof(cp_b) intersect {[3:$]};
      bins combined = (binsof(cp_a) intersect {1} || binsof(cp_b) intersect {2}) && ! binsof(cp_a) intersect {3};
      bins listed = '{ '{1, 2}, '{3, 4} };
    }
  endgroup

  covergroup cg_excluded_products(int bad) @(posedge clk);
    cx_variables : cross v_a, v_b {
      option.cross_retain_auto_bins = 0;
      bins of_variable = binsof(v_a) intersect {7};
      ignore_bins ignored = binsof(v_a) intersect {5, [1:3]};
      illegal_bins illegal = binsof(v_b) intersect {bad};
    }
  endgroup
endmodule

// -----------------------------------------------------------------
// IEEE 1800-2023 19.7, 19.7.1: every coverage option at the levels that
// Table 19-2 and Table 19-4 allow.
// -----------------------------------------------------------------
module options_mod(input logic clk);
  parameter int SCALE = 4;
  bit [3:0] v_a, v_b;

  covergroup cg_instance_options @(posedge clk);
    option.name = "all";
    option.weight = 2;
    option.goal = 90;
    option.comment = "group";
    option.at_least = 3;
    option.auto_bin_max = 32;
    option.cross_num_print_missing = 5;
    option.cross_retain_auto_bins = 0;
    option.detect_overlap = 1;
    option.per_instance = 1;
    option.get_inst_coverage = 1;
    cp_options : coverpoint v_a {
      option.weight = 4;
      option.goal = 91;
      option.comment = "point";
      option.at_least = 6;
      option.auto_bin_max = 16;
      option.detect_overlap = 0;
    }
    cx_options : cross cp_options, v_b {
      option.weight = 7;
      option.goal = 92;
      option.comment = "cross";
      option.at_least = 8;
      option.cross_num_print_missing = 9;
      option.cross_retain_auto_bins = 1;
    }
  endgroup

  covergroup cg_type_options @(posedge clk);
    type_option.weight = 2;
    type_option.goal = 90;
    type_option.comment = "group";
    type_option.strobe = 1;
    type_option.merge_instances = 1;
    type_option.distribute_first = 1;
    type_option.real_interval = 0.5;
    cp_options : coverpoint v_a {
      type_option.weight = 3;
      type_option.goal = 91;
      type_option.comment = "point";
      type_option.real_interval = 0.25;
    }
    cx_options : cross cp_options, v_b {
      type_option.weight = 4;
      type_option.goal = 92;
      type_option.comment = "cross";
    }
  endgroup

  covergroup cg_option_values(int w, string inst_comment) @(posedge clk);
    option.comment = inst_comment;
    type_option.weight = SCALE;
    cp_values : coverpoint v_a {
      option.weight = w;
    }
  endgroup
endmodule

// -----------------------------------------------------------------
// IEEE 1800-2023 19.8.1: the formals of sample() hide the variables of the
// module that have the same names.
// -----------------------------------------------------------------
module sample_scope_mod;
  int value;
  bit flag, enable;
  int outer_only;

  covergroup cg_sample_scope with function sample(bit flag, int value, bit enable);
    cp_value : coverpoint value iff (enable) {
      bins one = {1} iff (flag);
    }
    cp_outer : coverpoint outer_only;
    cx_formals : cross value, flag iff (enable);
  endgroup
endmodule
