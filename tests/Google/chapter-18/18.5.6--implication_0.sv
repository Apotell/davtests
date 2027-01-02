// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: implication_0
:description: implication test
:tags: 18.5.6
*/

class a;
    rand int b1, b2;
    constraint c1 { b1 == 5; }
    constraint c2 { b1 == 5 -> b2 == 10; }
endclass

// 18.3, the examples
typedef enum {low, mid, high} AddrType;
class Bus;
    rand bit[15:0] addr;
    rand bit[31:0] data;
    constraint word_align {addr[1:0] == 2'b0;}
    constraint power_of_two { (data & (data - 1)) == 0; }
endclass
class MyBus extends Bus;
    rand AddrType atype;
    constraint addr_range
    {
        (atype == low ) -> addr inside { [0 : 15] };
        (atype == mid ) -> addr inside { [16 : 127]};
        (atype == high) -> addr inside {[128 : 255]};
    }
endclass

// 18.5.5, the example with an enum variable
class implies_mode;
    rand enum {little, big, other} mode;
    rand int len;
    constraint c_mode { (mode == little) -> len < 10; (mode == big) -> len > 100; }
endclass

// 18.5.5: integral and real conditions; 18.3: string operands in a subexpression without random variables
class implies_condition;
    rand int n, len;
    rand real r;
    string s;
    constraint c_int { n -> len > 1; }
    constraint c_real { r -> len > 2; }
    constraint c_compare { (r > 1.5) -> len > 3; }
    constraint c_string { (s == "on") -> len > 4; }
endclass

// 18.5.5: the constraint set is any constraint or an unnamed set
class implies_set;
    rand int n, len;
    constraint c_set { (n == 0) -> { len > 1; len < 5; } }
    constraint c_empty { (n == 1) -> { } }
    constraint c_nested { (n == 2) -> (len == 3) -> len == 4; }
    constraint c_if { (n == 3) -> if (len > 6) len == 7; else len == 2; }
    constraint c_soft { (n == 4) -> soft len == 8; }
    constraint c_inside { (n == 7) -> len inside { 3, 9 }; }
    constraint c_dist { (n == 5) -> len dist { 1 := 1, 2 := 3 }; }
    constraint c_unique { (n == 6) -> unique { len, n }; }
endclass
