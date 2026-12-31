// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: assign_in_expr_inv
:description: invalid assignment in expression test
:should_fail_because: blocking assignments within expression must be enclosed in parentheses
:tags: 11.3.6 11.2.2 11.3.1 11.4.11 11.4.13 11.9 11.12
*/
module top();

int a;
int b;
int c;

initial begin
	a = b = c = 5;	
end

endmodule

// Assignment operators where an expression cannot contain one (IEEE 1800-2023 Sec 11.3.6).
module assignment_contexts;
  int a, b;
  always @(posedge (a = 3)) b = 2;
endmodule

// Operands of a type the operator does not allow (IEEE 1800-2023 Sec 11.2.2, 11.3.1, 11.4.11, 11.9).
module operand_types;
  typedef struct { int x; } s1_t;
  typedef struct { int x; } s2_t;
  typedef union tagged { void Invalid; int Valid; } u_t;
  real r;
  int i, a1[4];
  shortint a2[4];
  s1_t s1;
  s2_t s2;
  u_t u;
  initial begin
    i = r % 2;
    i = ~r;
    i = r & 1;
    i = r | 1;
    i = r ^ 1;
    i = &r;
    i = |r;
    i = ^r;
    i = r << 1;
    i = r >>> 1;
    i = r === 1.0;
    i = r !== 1.0;
    i = r ==? 1.0;
    i = r !=? 1.0;
    r %= 2;
    r &= 1;
    r <<= 1;
    i = a1 == a2;
    i = s1 != s2;
    a1 = i ? a1 : a2;
    s1 = i ? s1 : s2;
    u = tagged Valid a1;
    u = tagged Valid s1;
  end
endmodule

// Uses of let that are not allowed (IEEE 1800-2023 Sec 11.12).
module let_rules;
  typedef struct { int x; } s_t;
  int i;
  s_t s;
  let_scope u();
  let typed(logic [3:0] x) = x;
  initial begin
    i = late(1);
    i = u.inner(1);
    i = typed(s);
  end
  let late(x) = x + 1;
endmodule

module let_scope;
  let inner(x) = x + 1;
endmodule

module let_clocking;
  logic clk;
  clocking cb @(posedge clk);
    let in_clocking(x) = x + 1;
  endclocking
endmodule

// A tolerance range is legal (IEEE 1800-2023 Sec 11.4.13).
module tolerance;
  logic in;
  initial in = 7 inside {[7 +/- 1]};
endmodule
