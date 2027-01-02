// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: foreach_iterative_constraints_0
:description: foreach iterative constraints test
:tags: 18.5.8.1
*/

class a;
    rand int B[5];
    constraint c { foreach ( B [ i ] ) B[i] == 5; }
endclass

// 18.5.7.1, the first example: a dynamic array
class fe_example;
    rand byte A[];
    constraint C1 { foreach ( A [ i ] ) A[i] inside {2,4,8,16}; }
    constraint C2 { foreach ( A [ j ] ) A[j] > 2 * j; }
endclass

// 18.5.7.1, the arrays of the second example; empty loop variables and commas at the end of the list
class fe_dims;
    rand int A[2][3][4];
    rand bit [3:0][2:1] B [5:1][4];
    constraint c_three { foreach ( A [ i, j, k ] ) A[i][j][k] > 0; }
    constraint c_skipped { foreach ( B [ q, r, , s ] ) B[q][r][0][s] == 1; }
    constraint c_second { foreach ( A [ , j ] ) A[0][j][1] > 2; }
    constraint c_short { foreach ( A [ j ] ) A[j][0][0] > 3; }
    constraint c_commas { foreach ( A [ j, , ] ) A[j][0][0] > 4; }
endclass

// 18.5.7.1: constraint sets, nested foreach, predicates, and other kinds of arrays
class fe_forms;
    rand int A[2][3];
    rand int q[$];
    rand int as[string];
    rand bit [7:0] v;
    rand byte x;
    string str;
    constraint c_set { foreach ( A [ i, j ] ) { A[i][j] > 5; A[i][j] < 9; } }
    constraint c_nested { foreach ( A [ i ] ) foreach ( A [ , j ] ) A[i][j] != 6; }
    constraint c_guard { foreach ( q [ k ] ) (k < 3) -> q[k + 1] > q[k]; }
    constraint c_assoc { foreach ( as [ s ] ) as[s] > 7; }
    constraint c_packed { foreach ( v [ n ] ) v[n] == 0; }
    constraint c_string { foreach ( str [ m ] ) x != str[m]; }
endclass
