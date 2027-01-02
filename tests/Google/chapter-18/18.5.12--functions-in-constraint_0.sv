// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: functions_in_constraints_0
:description: functions in constraints test
:tags: 18.5.12
*/

class a;
    rand int b1, b2;
    function int F (input int d);
        F=d;
    endfunction

    constraint c1 { b1 == 5; }
    constraint c2 { b2 == F(b1); }
endclass

// 18.5.11, the example: the number of ones in a packed array
class fn_ones;
    rand bit [9:0] v;
    rand int length;
    function int count_ones (bit [9:0] w);
        for (count_ones = 0; w != 0; w = w >> 1)
            count_ones += w & 1'b1;
    endfunction
    constraint C1 {length == count_ones( v ) ;}
    constraint C2
    {
        length == ((v>>9)&1) + ((v>>8)&1) + ((v>>7)&1) + ((v>>6)&1) + ((v>>5)&1) +
                  ((v>>4)&1) + ((v>>3)&1) + ((v>>2)&1) + ((v>>1)&1) + ((v>>0)&1);
    }
endclass

// 18.5.11, the example of the implicit variable ordering
class B;
    rand int x, y;
    function int F(int a); return a + 1; endfunction
    constraint C { x <= F(y); }
    constraint D { y inside {2, 4, 8}; }
endclass

// 18.5.11: functions declared in other places, other forms of calls, and calls in other kinds of constraints
package fn_pkg;
    function automatic int scale(int a, int b = 3); return a * b; endfunction
endpackage
function int fn_stateless(int a); return a + 1; endfunction
class fn_forms;
    rand int x, y;
    rand bit [3:0] q;
    rand B obj;
    static function int sf(int a, int b = 2); return a * b; endfunction
    virtual function int vf(); return 40; endfunction
    constraint c_scope { x < fn_forms::sf(y); }
    constraint c_package { x < fn_pkg::scale(y); }
    constraint c_unit { x < fn_stateless(y); }
    constraint c_named { x < sf(.b(3), .a(y)); }
    constraint c_this { x < this.vf(); }
    constraint c_brief { x < vf; }
    constraint c_object { x < obj.F(y); }
    constraint c_nested { x < sf(vf(), sf(y)); }
    constraint c_condition { if (sf(y) > 4) x > 5; }
    constraint c_inside { x inside { [0:sf(y)] }; }
    constraint c_system { $countones(q) < 3; }
endclass
