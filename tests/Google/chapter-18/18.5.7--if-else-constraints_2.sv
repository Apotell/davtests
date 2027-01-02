// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: if_else_constraints_2
:description: if-else constraints test
:tags: 18.5.7
*/

class a;
    rand int b1, b2;
    constraint c1 { b1 == 5; }
    constraint c2 { if (b1 == 0) b2 == 10;
                    else if (b1 == 5) b2 == 3; 
                    else b2 == 15;}
endclass

// 18.5.6, the examples with an enum variable
class if_mode;
    rand enum {little, big, other} mode;
    rand int len;
    constraint c_mode { if (mode == little) len < 10; else if (mode == big) len > 100; }
    constraint c_dangling { if (mode != big) if (mode == little) len < 11; else len > 101; }
endclass

// 18.5.6: integral and real conditions; 18.3: a string comparison without random variables
class if_condition;
    rand int n, len;
    rand real r;
    string s;
    constraint c_int { if (n) len > 1; }
    constraint c_real { if (r) len > 2; }
    constraint c_compare { if (r > 1.5) len > 3; }
    constraint c_string { if (s == "on") len > 4; }
endclass

// 18.5.6: both parts are any constraint or an unnamed set
class if_set;
    rand int n, len;
    constraint c_sets { if (n == 0) { len > 1; len < 5; } else { len > 6; len < 9; n > 7; } }
    constraint c_braces { if (n == 1) { if (len == 2) n == 3; } else len == 4; }
    constraint c_empty { if (n == 2) { } else { } }
    constraint c_implies { if (n == 3) (len == 5) -> n == 6; else len == 7; }
    constraint c_soft { if (n == 4) soft len == 8; else soft len == 9; }
    constraint c_dist { if (n == 5) len dist { 1 := 1, 2 := 3 }; else len inside { [1:5], 9 }; }
    constraint c_unique { if (n == 6) unique { len, n }; else len == 1; }
    constraint c_unique_else { if (n == 7) len == 1; else unique { len, n }; }
endclass
