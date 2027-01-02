// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: in-line_constraints--randomize_1
:description: in-line constraints test - randomize()
:tags: 18.7
*/

class a1;
    rand int x;
endclass

class a2;
    int x, y;

    task do_randomize(a1 obj, int x, int z);
        int result;
        result = obj.randomize() with {x > 0; x < y + z;};
    endtask
endclass

// 18.7, the first example
class SimpleSum;
    rand bit [7:0] x, y, z;
    constraint c {z == x + y;}
endclass
task InlineConstraintDemo(SimpleSum p);
    int success;
    success = p.randomize() with {x < y;};
endtask

// 18.7: all forms of constraints, inherited and dotted names, lists of identifiers, and calls in expressions
class inl_point;
    rand int v;
endclass
class inl_base;
    rand int b;
endclass
class inl_object extends inl_base;
    rand int x, y, z;
    rand int arr[4];
    rand inl_point point;
endclass
function int inl_forms(inl_object o);
    return o.randomize() with {
        x inside {[1:9]};
        soft y < 5;
        z dist {1 := 1, 2 := 3};
        (x > 3) -> y > 2;
        if (x > 4) z > 1; else z < 1;
        foreach (arr[i]) arr[i] > i;
        solve x before y;
        unique {x, y};
        disable soft y;
    };
endfunction
function int inl_inherited(inl_object o, int b); return o.randomize() with { b < 3; }; endfunction
function int inl_dotted(inl_object o, inl_point point); return o.randomize() with { point.v < 4; }; endfunction
function int inl_dotted_local(inl_object o, inl_point other); return o.randomize() with { x < other.v; }; endfunction
function int inl_list(inl_object o, int x, int y, int z); return o.randomize() with (x, point) { x < z; point.v < y; }; endfunction
function int inl_empty(inl_object o); return o.randomize() with { }; endfunction
function int inl_expression(inl_object o, int lim); return !o.randomize() with { x < lim; }; endfunction
