// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: static_constraint_blocks_0
:description: static constraint blocks test
:tags: 18.5.11
*/

class a;
    rand int b;

    static constraint c1 { b == 5; }
endclass



// 18.5.10: static on both the prototype and the external block, or on neither
class static_forms;
    rand int x;
    static constraint c_implicit;
    extern static constraint c_explicit;
    extern constraint c_neither;
endclass
static constraint static_forms::c_implicit { x != 1; }
static constraint static_forms::c_explicit { x != 2; }
constraint static_forms::c_neither { x != 3; }

// 18.5.10: a static pure constraint and an overriding constraint that is static too
virtual class static_base;
    rand int x;
    pure static constraint c_static;
    pure constraint c_plain;
endclass
class static_derived extends static_base;
    static constraint c_static { x != 4; }
    constraint c_plain { x != 5; }
endclass
