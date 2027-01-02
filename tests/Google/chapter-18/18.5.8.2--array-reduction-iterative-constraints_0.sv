// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: array_reduction_iterative_constraints_0
:description: array reduction iterative constraints test
:tags: 18.5.8.2
*/

class a;
    rand int B[5];
    constraint c { B.sum() == 5; }
endclass

// 18.5.7.2, the example
class red_example;
    rand bit [7:0] A[];
    constraint c1 {A.size == 5;}
    constraint c2 {A.sum() with (int'(item)) < 1000;}
endclass

// 18.5.7.2: all reduction methods of 7.12.3, and a reduction as part of other constraints
class red_forms;
    rand int A[4];
    rand int m[2][3];
    rand bit [3:0] n[3];
    rand int lim;
    constraint c_sum { n.sum() == 13; }
    constraint c_product { n.product() == 15; }
    constraint c_and { n.and() == 3; }
    constraint c_or { n.or() == 7; }
    constraint c_xor { n.xor() == 7; }
    constraint c_brief { A.sum < 101; }
    constraint c_iterator { A.sum(x) with (x > 6) == 1; }
    constraint c_inside { A.sum() inside { 8, 9 }; }
    constraint c_implied { (lim > 3) -> A.sum() == lim; }
    constraint c_foreach { foreach (m[i]) m[i].sum() < 10; }
    constraint c_nested { m.sum() with (item.sum() with (item)) < 11; }
endclass

// 18.5.7.2: the array has integral elements
class red_types;
    string s[3];
    rand real r[3];
    rand int m[2][3];
    constraint bad_string { s.sum() == 1; }   // ILLEGAL: elements of type string
    constraint bad_real { r.sum() > 1; }      // ILLEGAL: elements of type real
    constraint bad_array { m.sum() == 2; }    // ILLEGAL: elements are arrays, no with clause
endclass

// 18.5.11: functions in constraints that modify the constraints (rand_mode and constraint_mode are built-in methods)
class fn_modes;
    rand int x, y;
    constraint c_on { x > 0; }
    function int f_rand(int a);
        y.rand_mode(0);
        return a;
    endfunction
    function int f_constraint(int a);
        c_on.constraint_mode(0);
        return a;
    endfunction
    constraint bad_rand { x == f_rand(y); }              // ILLEGAL
    constraint bad_constraint { x == f_constraint(y); }  // ILLEGAL
endclass

// 18.5.7.1 and 18.5.12: the size of the array as a guard against an index out of bounds (size is a built-in method)
class size_guard;
    rand int A[];
    constraint c_sorted { foreach ( A[ k ] ) (k < A.size - 1) -> A[k + 1] > A[k]; }
endclass
