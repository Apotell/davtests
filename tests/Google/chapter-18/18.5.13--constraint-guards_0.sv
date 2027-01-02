// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: constraint_guards_0
:description: constraint guards test
:tags: 18.5.13
*/

class b;
    int d1;
endclass

class a;
    rand int b1;
    b next;

    constraint c1 { if (next == null) b1 == 5; }
endclass

// 18.5.12, the sorted list: without a guard, and with the guards if, implication and if-else
class SList;
    rand int n;
    rand SList next;
    constraint sort { n < next.n; }
    constraint sort_if { if( next != null ) n < next.n; }
    constraint sort_implied { (next != null) -> n < next.n; }
    constraint sort_else { if (next == null) n < 100; else n < next.n; }
endclass

// 18.5.12, examples 1 to 3: predicates of random variables, state variables and members of objects
class D;
    int x;
endclass
class C;
    rand int x, y;
    D a, b;
    constraint c1 { (x < y || a.x > b.x || a.x == 5 ) -> x+y == 10; }
    constraint c2 { (x < y && a.x > b.x && a.x == 5 ) -> x+y == 10; }
    constraint c3 { (x < y && (a.x > b.x || a.x ==5)) -> x+y == 10; }
endclass

// 18.5.12: comparison of two handles, negation, and the loop variable of an iterative constraint
class guard_forms;
    rand int v;
    rand int list[];
    int count;
    D d1, d2;
    constraint c_handles { if (d1 == d2) v == 1; }
    constraint c_not { if (!(d1 == null)) v > d1.x; }
    constraint c_loop { foreach (list[k]) (k < count) -> list[k] > 7; }
endclass
