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
