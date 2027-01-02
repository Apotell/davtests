// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: in-line_constraints--randomize_5
:description: in-line constraints test - randomize()
:tags: 18.7
*/

class a;
    rand int x;
    int y = -1;
endclass

function int F(a obj, int y);
    F = obj.randomize() with (x) { x > 0; x < y; };
endfunction

// 18.7: this and super in the constraint block name the randomized object, not the object that makes the call
class rw_base;
    rand int b;
endclass
class rw_object extends rw_base;
    rand int x;
    int k;
endclass
function int rw_this(rw_object o); return o.randomize() with { this.x < 3; }; endfunction
function int rw_super(rw_object o); return o.randomize() with { super.b < 3; }; endfunction
class rw_caller;
    int x, w;
    function int in_this(rw_object o); return o.randomize() with { this.x < 3; }; endfunction
    function int in_super(rw_object o); return o.randomize() with { super.b < 3; }; endfunction
    function int in_local(rw_object o); return o.randomize() with { x < local::this.x; }; endfunction
    function int in_object(rw_object o); return o.randomize() with { x < local::o.k; }; endfunction
    // ILLEGAL: the randomized object has no w, and its base class has no x
    function int bad_this(rw_object o); return o.randomize() with { this.w < 3; }; endfunction
    function int bad_super(rw_object o); return o.randomize() with { super.x < 3; }; endfunction
    // ILLEGAL: names that neither scope declares, or that are not in the scope they start in
    function int bad_name(rw_object o); return o.randomize() with { x < nowhere; }; endfunction
    function int bad_list(rw_object o); return o.randomize() with (x) { k < 3; }; endfunction
    function int bad_local(rw_object o); return o.randomize() with { x < local::k; }; endfunction
endclass

// 18.7, footnote 43, ILLEGAL: a scope randomize with an identifier list or with null
function int scope_list(int n); return std::randomize(n) with (n) { n < 10; }; endfunction
function int scope_list_short(int n); return randomize(n) with (n) { n < 10; }; endfunction
function int scope_null(); return std::randomize(null); endfunction
function int scope_null_short(); return randomize(null); endfunction

// 18.8: rand_mode() (here, as it is a built-in method and this file is compiled with the built-in methods)
typedef struct {
    rand int m;
} rm_struct;
class rm_object extends rw_object;
    rand int arr[3];
    rand rm_struct s;
    int plain;
    rand rw_object other;
    function void rm_own(); plain.rand_mode(0); endfunction  // ILLEGAL: not rand or randc
endclass
function void rm_element(rm_object o); o.arr[0].rand_mode(0); endfunction
function void rm_member(rm_object o); o.s.m.rand_mode(0); endfunction
// ILLEGAL: the variable does not exist
function void rm_missing(rm_object o); o.nowhere.rand_mode(0); endfunction
function int rm_missing_state(rm_object o); return o.nowhere.rand_mode(); endfunction
// ILLEGAL: the variable is not rand or randc
function void rm_plain(rm_object o); o.plain.rand_mode(0); endfunction
function void rm_inherited(rm_object o); o.k.rand_mode(0); endfunction
function void rm_other(rm_object o); o.other.k.rand_mode(0); endfunction
function int rm_plain_state(rm_object o); return o.plain.rand_mode(); endfunction
// ILLEGAL: the function that returns the state needs a single variable
function int rm_object_state(rm_object o); return o.rand_mode(); endfunction
function int rm_array_state(rm_object o); return o.arr.rand_mode(); endfunction

// 18.9, ILLEGAL: constraint_mode() of a constraint that does not exist; x is a variable
function void cm_missing(rw_object o); o.nowhere.constraint_mode(0); endfunction
function int cm_missing_state(rw_object o); return o.nowhere.constraint_mode(); endfunction
function void cm_variable(rw_object o); o.x.constraint_mode(0); endfunction

// 18.11, ILLEGAL: the arguments of randomize() are names of properties of the object
function int iv_expression(rm_object o); return o.randomize(x + 1); endfunction
function int iv_literal(rm_object o); return o.randomize(3); endfunction
function int iv_element(rm_object o); return o.randomize(arr[0]); endfunction
function int iv_missing(rm_object o); return o.randomize(nowhere); endfunction
function int iv_local(rm_object o, int loc); return o.randomize(loc); endfunction
function int iv_dotted(rm_object o); return o.randomize(other.x); endfunction

// 18.12: a scope randomize without arguments, which checks its constraints
function int sr_check(int n); return std::randomize() with { n < 10; }; endfunction
// ILLEGAL: the arguments are variables
function int sr_expression(int n); return std::randomize(n + 1); endfunction
function int sr_literal(); return std::randomize(5); endfunction
