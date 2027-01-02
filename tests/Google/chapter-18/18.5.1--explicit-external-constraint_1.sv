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
