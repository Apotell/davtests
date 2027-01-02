// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: explicit_external_constraint_1
:description: explicit external constraint test
:should_fail_because: explicit contraint needs to be defined
:tags: 18.5.1
:type: simulation
*/

class a;
    rand int b;
    extern constraint c;
endclass

// 18.3: constraints support only 2-state values, no 4-state values and operators.
class four_state_C;
  rand logic [3:0] x;
  rand int i;
  constraint fs_case_eq { x === 1; }
  constraint fs_case_ne { x !== 0; }
  constraint fs_condition { (x === 2) -> i > 0; }
  constraint fs_implied { (x == 2) -> i === 1; }
  constraint fs_if { if (x !== 1) i > 0; }
  constraint fs_x { x == 4'bx01x; }
  constraint fs_z { x == 4'b1z01; }
  constraint fs_fill { x == 'x; }
  constraint fs_dist { x dist { 4'bxx00 := 1, 3 := 1 }; }
endclass

// 18.3: operands are integral or real; others only in a subexpression with an integral or real result and no random variable.
class operand_types_C;
  rand bit [7:0] b;
  string s;
  chandle ch;
  constraint op_string { s; }
  constraint op_chandle { ch; }
  constraint op_random { s == string'(b); }
  constraint op_implies { s -> b > 0; } // 18.5.5 too: the expression is integral or real
endclass

// 18.5.6: the condition of an if-else constraint is integral or real.
class if_condition_C;
  rand int b;
  string s;
  chandle ch;
  constraint if_string { if (s) b > 0; }
  constraint if_chandle { if (ch) b > 0; else b < 0; }
endclass

// 18.5.7.1: not more loop variables than dimensions, none named like the array, none used outside the foreach.
class foreach_C;
  rand int x, a[4], m[2][3], d[];
  rand bit [3:0] p;
  rand bit [1:0] pa[3];
  rand bit one;
  rand real r;
  constraint fe_over { foreach (a[i, j]) x > 0; }
  constraint fe_over_two { foreach (m[i, j, k]) x > 0; }
  constraint fe_over_dynamic { foreach (d[i, j]) x > 0; }
  constraint fe_over_packed { foreach (p[i, j]) x > 0; }
  constraint fe_over_both { foreach (pa[i, j, k]) x > 0; }
  constraint fe_over_empty { foreach (a[, j]) x > 0; }
  constraint fe_name { foreach (a[a]) x > 0; }
  constraint fe_name_second { foreach (m[i, m]) x > 0; }
  constraint fe_scope { foreach (a[n]) a[n] > 0; x > n; }
  constraint fe_bit { foreach (one[i]) x > 0; }
  constraint fe_real { foreach (r[i]) x > 0; }
endclass

// 18.5.9: no circular ordering; the variables are integral or real.
class ordering_C;
  rand int a, b, c;
  rand ordering_C h;
  constraint so_two { solve a before b; solve b before a; }
  constraint so_self { solve c before c; }
  constraint so_handle { solve h before c; }
endclass
class ordering_random_C;
  rand int a, b;
  randc bit [3:0] cyc;
  int state;
  constraint so_state { solve state before a; }
  constraint so_state_list { solve a before b, state; }
  constraint so_randc { solve cyc before a; }
  constraint so_randc_list { solve a, cyc before b; }
endclass
class ordering_blocks_C;
  rand int a, b, c;
  constraint so_first { solve a before b; }
  constraint so_second { solve b before c; }
  constraint so_third { solve c before a; }
endclass

// 18.5.10: static on both the prototype and the external block, or on neither.
class static_C;
  rand int x;
  static constraint st_implicit;
  extern static constraint st_explicit;
  constraint st_implicit_block;
  extern constraint st_explicit_block;
endclass
constraint static_C::st_implicit { x > 0; }
constraint static_C::st_explicit { x > 1; }
static constraint static_C::st_implicit_block { x > 2; }
static constraint static_C::st_explicit_block { x > 3; }

// 18.5.10: an overriding constraint is static if and only if the pure constraint is.
virtual class static_pure_C;
  rand int x;
  pure static constraint st_pure_static;
  pure constraint st_pure_plain;
endclass
class static_override_C extends static_pure_C;
  constraint st_pure_static { x > 4; }
  static constraint st_pure_plain { x > 5; }
endclass

// 18.5.11: no output, inout or ref arguments; const ref is legal.
class fn_args_C;
  rand int x, y;
  rand int q[3];
  int st;
  function int fo(int a, output int b); b = a; return a; endfunction
  function int fio(inout int a); return a; endfunction
  function int fr(ref int a); return a; endfunction
  function int fcr(const ref int a); return a; endfunction
  function int id(int a); return a; endfunction
  constraint fa_output { x == fo(y, st); }
  constraint fa_inout { x == fio(st); }
  constraint fa_ref { x == fr(st); }
  constraint fa_if { if (fr(st) > 1) x > 0; }
  constraint fa_foreach { foreach (q[i]) q[i] > fr(st); }
  constraint fa_nested { x > id(fr(st)); }
  constraint fa_const_ref { x > fcr(y); }
endclass

// 18.5.11: no side effects, and automatic or without state information.
int fn_global;
function int fn_counter(int a); static int n; n = n + a; return n; endfunction
class fn_effects_C;
  rand int x, y;
  int st;
  function int f_property(int a);
    st = a;
    return a;
  endfunction
  function int f_global(int a);
    fn_global = a;
    return a;
  endfunction
  function int f_state(int a); static int n = 0; n++; return n; endfunction
  constraint fn_property { x == f_property(y); }
  constraint fn_outside { x == f_global(y); }
  constraint fn_static { x == fn_counter(y); }
  constraint fn_local { x == f_state(y); }
endclass

// 18.5.11: no circular implicit ordering.
class fn_circle_C;
  rand int x, y, a, b, c;
  function int id(int v); return v; endfunction
  constraint ci_two { x < id(y); y < id(x); }
  constraint ci_first { a < id(b); }
  constraint ci_second { b < id(c); }
  constraint ci_third { c < id(a); }
endclass

// 18.5.9, Syntax 18-8: an ordering constraint is an item of a constraint block, not of a constraint set, and it orders
// variables, not expressions.
class ordering_syntax_C;
  rand int a, b;
  constraint sx_set { if (a > 0) { solve a before b; } }
endclass
class ordering_expression_C;
  rand int a, b;
  constraint sx_expression { solve a + 1 before b; }
endclass

// 18.5.10, footnote 11: no override specifier with static.
class static_specifier_C;
  static constraint :initial st_initial { }
endclass
