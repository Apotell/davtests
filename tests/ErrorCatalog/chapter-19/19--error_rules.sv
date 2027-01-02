/*
:name: chapter19_error_rules
:description: IEEE 1800-2023 Clause 19 (Functional coverage) error scenarios
:tags: 19.3 19.5 19.5.1.1 19.5.1.2 19.5.7 19.6 19.6.1.2 19.7 19.7.1 19.8.1
*/

// catalog row 672 | 19.3 | COMP
// When a covergroup specifies a list of formal arguments, its instances
// shall provide to the new operator all the actual arguments that are not
// defaulted.
module r672_m;
  bit clk;
  covergroup r672_cg (int a, int b) @(posedge clk);
    coverpoint a;
  endgroup
  r672_cg ci = new(1);
endmodule

// catalog row 680 | 19.5 | COMP
// A coverpoint name has limited visibility: an identifier may refer to a
// coverpoint only in the coverpoint list of a cross declaration, in a
// hierarchical name prefixed by a covergroup variable, or after :: where the
// left operand refers to a covergroup. Any other use is illegal.
module r680_m;
  bit clk;
  int x;
  covergroup r680_cg @(posedge clk);
    r680_e: coverpoint x;
    r680_e.option.weight = 2;
  endgroup
endmodule

// catalog row 682 | 19.5 | LINT
// Global and instance constants referenced from a covergroup_expression
// shall be members of the enclosing class.
class r682_Other;
  const int lim = 7;
endclass
class r682_C;
  bit e;
  int x;
  r682_Other o;
  covergroup r682_cv @e;
    coverpoint x { bins b = {[0:o.lim]}; }
  endgroup
endclass

// catalog row 684 | 19.5 | LINT
// Functions participating in a covergroup_expression shall not contain
// output, inout, or ref arguments (const ref is allowed).
module r684_m;
  bit clk;
  int x;
  function int r684_f(ref int r); return r; endfunction
  int v;
  covergroup r684_cg @(posedge clk);
    coverpoint x { bins b = {[0:r684_f(v)]}; }
  endgroup
endmodule

// catalog row 685 | 19.5 | LINT
// Functions participating in a covergroup_expression shall be automatic (or
// preserve no state information) and have no side effects.
module r685_m;
  bit clk;
  int x;
  function int r685_f(); static int cnt; cnt++; return cnt; endfunction
  covergroup r685_cg @(posedge clk);
    coverpoint x { bins b = {[0:r685_f()]}; }
  endgroup
endmodule

// catalog row 688 | 19.5 | COMP
// Bins shall not be automatically created for coverpoints of real
// expressions; therefore a coverpoint of a real expression shall specify at
// least one explicit bins construct.
module r688_m;
  bit clk;
  real r;
  covergroup r688_cg @(posedge clk);
    cpr: coverpoint r;
  endgroup
endmodule

// catalog row 694 | 19.5.1.1 | COMP
// When a coverpoint name is used in place of the covergroup_range_list of a
// bin, only the name of the coverpoint containing the bin being defined
// shall be allowed; no other coverpoint names shall be permitted.
module r694_m;
  bit clk;
  int x, y;
  covergroup r694_cg @(posedge clk);
    r694_a: coverpoint x;
    r694_b: coverpoint y { bins f[] = r694_a with (item > 0); }
  endgroup
endmodule

// catalog row 696 | 19.5.1.2 | COMP
// Identifiers declared within the covergroup (such as coverpoint identifiers
// and bin identifiers) are not visible in a set_covergroup_expression.
module r696_m;
  bit clk;
  int x, y;
  covergroup r696_cg @(posedge clk);
    r696_a: coverpoint x;
    r696_b: coverpoint y { bins s[] = r696_a; }
  endgroup
endmodule

// catalog row 705 | 19.5.7 | COMP
// An implementation shall issue a warning if the effective type of the
// coverpoint expression is unsigned and a bins expression b is signed with a
// negative value; the offending element does not participate in the bins
// values.
module r705_m;
  bit clk;
  bit [2:0] p1;
  covergroup r705_g1 @(posedge clk);
    coverpoint p1 { bins b2 = {-1, [1:7]}; }
  endgroup
endmodule

// catalog row 706 | 19.5.7 | COMP
// An implementation shall issue a warning if assigning a bins expression b
// to a variable of the effective type of the coverpoint expression would
// yield a value that is not equal to b under normal == comparison rules.
module r706_m;
  bit clk;
  bit [2:0] p1;
  covergroup r706_g1 @(posedge clk);
    coverpoint p1 { bins b1 = {1, [2:5], [6:10]}; }
  endgroup
endmodule

// catalog row 707 | 19.5.7 | COMP
// An implementation shall issue a warning if a bins expression b yields a
// value with any x or z bits (this rule does not apply to wildcard bins).
module r707_m;
  bit clk;
  logic [3:0] p;
  covergroup r707_g1 @(posedge clk);
    coverpoint p { bins bx = {4'b10x1}; }
  endgroup
endmodule

// catalog row 711 | 19.6 | COMP
// A cross name has limited visibility: an identifier may refer to a cross
// only in a hierarchical name prefixed by a covergroup variable, or after ::
// where the left operand refers to a covergroup.
module r711_m;
  bit clk;
  int a, b;
  covergroup r711_cg @(posedge clk);
    r711_ca: coverpoint a;
    r711_cb: coverpoint b;
    r711_crs: cross r711_ca, r711_cb;
    r711_crs.option.weight = 2;
  endgroup
endmodule

// catalog row 713 | 19.6.1.2 | COMP
// When a cross_identifier is used as a select_expression, only the
// cross_identifier of the enclosing cross may be used; other
// cross_identifiers shall be disallowed.
module r713_m;
  bit clk;
  int a, b;
  covergroup r713_cg @(posedge clk);
    r713_ca: coverpoint a;
    r713_cb: coverpoint b;
    r713_X: cross r713_ca, r713_cb;
    r713_Y: cross r713_ca, r713_cb { bins p = r713_X with (r713_ca < r713_cb); }
  endgroup
endmodule

// catalog row 719 | 19.7 | COMP
// The weight specified for option.weight (and type_option.weight) shall be a
// non-negative integral value.
module r719_m;
  bit clk;
  int x;
  covergroup r719_cg @(posedge clk);
    option.weight = -1;
    coverpoint x;
  endgroup
endmodule

// catalog row 720 | 19.7 | COMP
// The per_instance and get_inst_coverage options can only be set in the
// covergroup definition; they cannot be assigned procedurally after
// instantiation.
module r720_m;
  bit clk;
  int x;
  covergroup r720_cg @(posedge clk);
    coverpoint x;
  endgroup
  r720_cg ci = new;
  initial ci.option.per_instance = 1;
endmodule

// catalog row 721 | 19.7 | COMP
// The auto_bin_max, detect_overlap, and cross_retain_auto_bins options can
// only be set in the covergroup or coverpoint definition, not assigned
// procedurally.
module r721_m;
  bit clk;
  int x;
  covergroup r721_cg @(posedge clk);
    r721_a: coverpoint x;
  endgroup
  r721_cg ci = new;
  initial ci.r721_a.option.auto_bin_max = 128;
endmodule

// catalog row 722 | 19.7 | COMP
// Each instance coverage option may only be specified at the syntactic
// levels permitted by Table 19-2 (e.g., name and per_instance only at the
// covergroup level).
module r722_m;
  bit clk;
  int a, b;
  covergroup r722_cg @(posedge clk);
    r722_ca: coverpoint a { option.name = "cp"; }
    r722_cb: coverpoint b;
  endgroup
endmodule

// catalog row 723 | 19.7 | COMP
// When option.detect_overlap is true, a warning is issued if there is an
// overlap between the range list (or transition list) of two bins of a
// coverpoint.
module r723_m;
  bit clk;
  bit [7:0] v;
  covergroup r723_cg @(posedge clk);
    coverpoint v {
      option.detect_overlap = 1;
      bins b1 = {[0:10]};
      bins b2 = {[5:20]};
    }
  endgroup
endmodule

// catalog row 725 | 19.7.1 | COMP
// The strobe and real_interval type options can only be set in the
// covergroup definition, not assigned procedurally.
module r725_m;
  bit clk;
  int x;
  covergroup r725_cg @(posedge clk);
    coverpoint x;
  endgroup
  initial r725_cg::type_option.strobe = 1;
endmodule

// catalog row 726 | 19.7.1 | COMP
// Each covergroup type option may only be specified at the syntactic levels
// permitted by Table 19-4; real_interval is not allowed in a cross.
module r726_m;
  bit clk;
  int a, b;
  covergroup r726_cg @(posedge clk);
    r726_ca: coverpoint a;
    r726_cb: coverpoint b;
    r726_x: cross r726_ca, r726_cb { type_option.real_interval = 0.5; }
  endgroup
endmodule

// catalog row 728 | 19.8.1 | COMP
// It shall be an error to use a formal argument of an overridden sample
// method in any context other than a coverpoint or a conditional guard
// expression.
module r728_m;
  covergroup r728_C1 with function sample (bit b);
    option.per_instance = b;
  endgroup
endmodule

// 19.4: the covergroup variable shall not be assigned outside the new()
// method of the parent class. Only the assignment in new() is legal.
class embedded_assign;
  bit a;
  covergroup cg_assign;
    coverpoint a;
  endgroup
  function new();
    cg_assign = new;
  endfunction
  function void reset();
    cg_assign = new;
  endfunction
endclass
module embedded_assign_m;
  embedded_assign obj = new;
  initial obj.cg_assign = null;
endmodule

// 19.4: a derived covergroup shall not define a new coverage model for class
// properties that are local to the base class.
class embedded_base;
  local bit secret;
  bit shared;
  covergroup cg_base;
    coverpoint secret;
  endgroup
endclass
class embedded_derived extends embedded_base;
  covergroup extends cg_base;
    coverpoint shared;
    coverpoint secret;
  endgroup
endclass

// 19.5: data types of coverpoints. The type shall be integral or real, the
// expression shall be assignment compatible with it, and a real coverpoint
// needs explicit bins.
module point_types_m;
  bit clk;
  int a;
  real r;
  string s;
  covergroup cg_types @(posedge clk);
    string cp_string : coverpoint s;
    cp_inferred : coverpoint s;
    int cp_compat : coverpoint s;
    real cp_real : coverpoint r;
  endgroup
endmodule

// 19.5: a coverpoint label names a scope, so it cannot be declared twice. The
// name of an unlabeled coverpoint of a variable is that variable's name.
module point_labels_m;
  bit clk;
  int x, y;
  covergroup cg_labels @(posedge clk);
    coverpoint x;
    x : coverpoint y;
    b : coverpoint y;
    b : cross x, y;
  endgroup
endmodule

// 19.5: a coverpoint name cannot be used as a value.
module point_name_m;
  bit clk;
  int a;
  covergroup cg_name @(posedge clk);
    only_point : coverpoint a;
    cp_bad : coverpoint only_point;
  endgroup
endmodule

// 19.5: what a covergroup_expression may use.
module point_values_m;
  bit clk;
  int a, global_var;
  function automatic int f_const_ref(const ref int x); return x; endfunction
  function automatic int f_output(int x, output int y); y = x; return x; endfunction
  function automatic int f_inout(inout int x); return x; endfunction
  function automatic int f_global(int x); return x + global_var; endfunction
  covergroup cg_values(ref int by_ref, input int by_value) @(posedge clk);
    cp_values : coverpoint a {
      bins b_variable = {[0:global_var]};
      bins b_ref = {[0:by_ref]};
      bins b_const_ref = {[0:f_const_ref(by_value)]};
      bins b_output = {[0:f_output(by_value, global_var)]};
      bins b_inout = {[0:f_inout(global_var)]};
      bins b_global = {[0:f_global(by_value)]};
      bins b_system = {[0:$urandom]};
      ignore_bins b_default = default;
    }
  endgroup
endmodule

// 19.5: initializers of the instance constants that a covergroup uses.
class constant_late;
  const int lim;
  bit [3:0] a;
  covergroup cg_late;
    coverpoint a { bins b = {[0:lim]}; }
  endgroup
  function new();
    cg_late = new;
    lim = 5;
  endfunction
endclass
class constant_loop;
  const int lim;
  bit [3:0] a;
  covergroup cg_loop;
    coverpoint a { bins b = {[0:lim]}; }
  endgroup
  function new();
    for (int i = 0; i < 1; i++) begin
      lim = 6;
      cg_loop = new;
    end
  endfunction
endclass
class constant_fork;
  const int lim;
  bit [3:0] a;
  covergroup cg_fork;
    coverpoint a { bins b = {[0:lim]}; }
  endgroup
  function new();
    fork
      begin
        lim = 7;
        cg_fork = new;
      end
    join_none
  endfunction
endclass

// 19.5: a coverpoint with a data type needs a label.
module point_unlabeled_m;
  bit clk;
  bit [3:0] v;
  covergroup cg_unlabeled @(posedge clk);
    bit [3:0] coverpoint v;
  endgroup
endmodule

// 19.5.1 to 19.5.6: bins that a real coverpoint cannot have.
module bins_real_m;
  bit clk;
  real r;
  covergroup cg_real @(posedge clk);
    coverpoint r {
      bins ok = {[0.0:1.0]};
      bins real_open[] = default;
      bins real_fixed[3] = default;
      bins real_with = {[2.0:3.0]} with (item > 2.5);
      bins real_steps = (1.0 => 2.0);
      wildcard bins real_wild = {[4.0:5.0]};
    }
  endgroup
endmodule

// 19.5.1.2: the arrays that can define a bin.
module bins_array_m;
  bit clk;
  bit [3:0] v;
  covergroup cg_array(int by_key[int], string names[$]) @(posedge clk);
    coverpoint v {
      bins array_assoc = by_key;
      bins array_string[] = names;
    }
  endgroup
endmodule

// 19.5.2, 19.5.5, 19.5.6: transitions of unbounded length and of length 0.
module bins_steps_m;
  bit clk;
  bit [3:0] v;
  covergroup cg_steps @(posedge clk);
    coverpoint v {
      bins open_nonconsecutive[] = (3 [= 2]);
      bins open_goto[] = (3 [-> 2]);
      bins zero_single = (3);
      bins zero_repeat = (3 [* 1]);
      ignore_bins ignore_unbounded = (3 [= 2]);
      illegal_bins illegal_unbounded = (3 [-> 2]);
    }
  endgroup
endmodule

// 19.5.2: legal transitions.
module bins_legal_steps_m;
  bit clk;
  bit [3:0] v;
  covergroup cg_legal_steps @(posedge clk);
    cp_legal : coverpoint v {
      bins two_sets = (1 => 2), (3 => 4);
      bins consecutive = (6 [* 5]);
      bins goto_steps = (7 [-> 2] => 1);
      bins nonconsecutive = (1 => 8 [= 2] => 4);
    }
  endgroup
endmodule

// 19.5.7: the LRM example with a signed coverpoint, which holds -4 to 3.
module bins_signed_m;
  bit clk;
  bit signed [2:0] p2;
  covergroup cg_signed @(posedge clk);
    coverpoint p2 {
      bins b3 = {1, [2:5], [6:10]};
      bins b4 = {-1, [1:10], 15};
    }
  endgroup
endmodule

// 19.5.2: a default sequence bin cannot be an array.
module bins_sequence_m;
  bit clk;
  bit [3:0] v;
  covergroup cg_sequence @(posedge clk);
    coverpoint v {
      bins other[] = default sequence;
    }
  endgroup
endmodule

// 19.6: a real variable, and a coverpoint of another covergroup, in a cross.
module cross_items_m;
  bit clk;
  bit [3:0] v;
  real r;
  covergroup cg_first @(posedge clk);
    cp_first : coverpoint v;
    cx_direct_real : cross cp_first, r;
  endgroup
  covergroup cg_second @(posedge clk);
    cp_second : coverpoint v;
    cx_other_group : cross cp_second, cp_first;
  endgroup
endmodule

// 19.6: a cross name has limited visibility.
module cross_name_m;
  bit clk;
  bit [3:0] v, w;
  covergroup cg_names @(posedge clk);
    cp_v : coverpoint v;
    cx_named : cross cp_v, w;
    cp_of_cross : coverpoint cx_named;
    cx_of_cross : cross cx_named, cp_v;
  endgroup
  initial v = cx_named;
endmodule

// 19.6: a function declared in a cross is local to that cross.
module cross_function_m;
  bit clk;
  bit [3:0] v, w;
  covergroup cg_functions @(posedge clk);
    cp_v : coverpoint v;
    cx_owner : cross cp_v, w {
      function int cross_local(int value);
        return value;
      endfunction
    }
    cp_outside : coverpoint w {
      bins outside_cross = {cross_local(1)};
    }
  endgroup
  initial v = cross_local(2);
endmodule

// 19.6.1.2: legal with clauses in cross bins.
module cross_with_m;
  bit clk;
  bit [3:0] v, w;
  covergroup cg_with @(posedge clk);
    cp_v : coverpoint v;
    cp_w : coverpoint w;
    cx_with : cross cp_v, cp_w {
      bins with_select = binsof(cp_v) with (cp_v == cp_w);
      bins with_cross = cx_with with (cp_v > cp_w);
      bins whole_cross = cx_with;
    }
  endgroup
endmodule

// 19.6.1, 19.6.1.2, 19.6.1.4: cross bins that are not legal.
module cross_bad_bins_m;
  bit clk;
  bit [3:0] v, w;
  covergroup cg_bad_bins @(posedge clk);
    cp_v : coverpoint v { bins low = {[0:3]}; }
    cp_w : coverpoint w;
    cx_bad_bins : cross cp_v, cp_w {
      bins missing_bin = binsof(cp_v.no_such_bin);
      bins zero_matches = cx_bad_bins with (cp_v < cp_w) matches 0;
      bins not_a_queue = 5;
    }
  endgroup
endmodule

// 19.6.1.3: the types that a cross defines.
module cross_types_m;
  bit clk;
  bit [3:0] v, w;
  covergroup cg_types @(posedge clk);
    cp_v : coverpoint v;
    cp_w : coverpoint w;
    cx_types : cross cp_v, cp_w {
      function int use_tuple(int value);
        CrossValType tuple;
        return value;
      endfunction
      function CrossQueueType make_tuples(int count);
      endfunction
    }
  endgroup
  CrossValType outside_tuple;
  CrossQueueType outside_queue;
endmodule

// 19.7: instance options at levels that Table 19-2 does not allow.
module option_levels_m;
  bit clk;
  bit [3:0] v, w;
  covergroup cg_option_levels @(posedge clk);
    cp_levels : coverpoint v {
      option.per_instance = 1;
      option.get_inst_coverage = 1;
      option.cross_num_print_missing = 2;
      option.cross_retain_auto_bins = 0;
    }
    cx_levels : cross cp_levels, w {
      option.name = "x";
      option.per_instance = 0;
      option.get_inst_coverage = 0;
      option.auto_bin_max = 4;
      option.detect_overlap = 1;
    }
  endgroup
endmodule

// 19.7.1: type options at levels that Table 19-4 does not allow.
module type_option_levels_m;
  bit clk;
  bit [3:0] v, w;
  covergroup cg_type_option_levels @(posedge clk);
    cp_type_levels : coverpoint v {
      type_option.strobe = 1;
      type_option.merge_instances = 1;
      type_option.distribute_first = 1;
    }
    cx_type_levels : cross cp_type_levels, w {
      type_option.strobe = 0;
      type_option.merge_instances = 0;
      type_option.distribute_first = 0;
    }
  endgroup
endmodule

// 19.7, 19.7.1: values of options.
module option_values_m;
  bit clk;
  bit [3:0] v;
  covergroup cg_option_twice(int formal) @(posedge clk);
    option.goal = 90;
    option.goal = 95;
    type_option.comment = "first";
    type_option.comment = "second";
    type_option.goal = formal;
    type_option.weight = -2;
    coverpoint v;
  endgroup
endmodule

// 19.8.1: formals that an overridden sample method cannot have.
module sample_formals_m;
  covergroup cg_sample_output with function sample(output int sampled_out);
    coverpoint sampled_out;
  endgroup
  covergroup cg_sample_inout with function sample(inout int sampled_inout);
    coverpoint sampled_inout;
  endgroup
  covergroup cg_same_name(int twice) with function sample(int twice, bit b);
    coverpoint b;
  endgroup
endmodule

// 19.8.1: a sample formal outside a coverpoint or a guard expression.
module sample_context_m;
  covergroup cg_sample_context with function sample(int sampled);
    coverpoint sampled {
      bins sampled_bound = {[0:sampled]};
    }
  endgroup
endmodule
