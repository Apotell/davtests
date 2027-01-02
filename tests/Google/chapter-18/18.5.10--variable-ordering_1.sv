// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: variable_ordering_1
:description: variable ordering test
:should_fail_because: randc vars are not allowed, they are always solved before any other
:tags: 18.5.10
:type: simulation
*/

class a;
    rand bit b1;
    randc int b2;

    constraint c1 { b1 -> b2 == 0; }
    constraint c2 { solve b1 before b2; }
endclass

// Parentheses in a constraint_primary (Syntax 18-2, footnote 12): legal after an array built-in method only.
class p_size;
    rand int arr[];
    rand int x;
    constraint c_size { solve arr.size() before x; }
endclass
class p_before;
    rand int x, y;
    constraint c_before { solve x() before y; }
endclass
class p_after;
    rand int x, y;
    constraint c_after { solve y before x(); }
endclass
class p_element;
    rand int arr[2];
    rand int x;
    constraint c_element { solve arr[0]() before x; }
endclass
class p_disable;
    rand int x;
    constraint c_disable { disable soft x(); }
endclass
