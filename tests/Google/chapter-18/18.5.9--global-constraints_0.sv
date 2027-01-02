// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: global_constraints_0
:description: global constraints test
:tags: 18.5.9
*/

class a;
    rand int v;
endclass

class b;
    rand a aObj;
    rand int v;

    constraint c { aObj.v < v; }
endclass

// 18.5.8, the example: an ordered binary tree
class A;
    rand bit [7:0] v;
endclass
class B extends A;
    rand A left;
    rand A right;
    constraint heapcond {left.v <= v; right.v > v;}
endclass

// 18.5.8: "The definition is recursive": variables of objects in objects, in arrays, and of a state object
class forest;
    rand B tree;
    rand A leaves[3];
    A fixed;
    rand forest next;
    constraint c_path { tree.left.v < 5; }
    constraint c_this { this.tree.v == 6; }
    constraint c_next { next.tree.right.v != 7; }
    constraint c_element { leaves[1].v == 18; }
    constraint c_each { foreach (leaves[i]) leaves[i].v > 9; }
    constraint c_state { tree.v > fixed.v; }
endclass
