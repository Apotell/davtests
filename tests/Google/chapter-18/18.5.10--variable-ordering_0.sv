// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: variable_ordering_0
:description: variable ordering test
:tags: 18.5.10
*/

class a;
    rand bit b1;
    rand int b2;

    constraint c1 { b1 -> b2 == 0; }
    constraint c2 { solve b1 before b2; }
endclass


// 18.5.9, the example
class B;
    rand bit s;
    rand bit [31:0] d;
    constraint c { s -> d == 0; }
    constraint order { solve s before d; }
endclass

// 18.5.9: lists of variables, ordering constraints next to value constraints, and other kinds of variables
class ordering;
    rand int x, y, z, v, w;
    rand int arr[3];
    rand real r;
    rand B obj;
    constraint c_lists { solve x, y before z, v, w; }
    constraint c_flexible { x == 0; x < y; solve y before x; }
    constraint c_chain { solve z before v; solve v before w; }
    constraint c_elements { solve arr[0] before arr[2]; }
    constraint c_members { solve obj.s before this.x; }
    constraint c_real { solve r before x; }
endclass
