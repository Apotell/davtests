// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: uniqueness_constraints_0
:description: uniqueness constraints test
:tags: 18.5.5
*/

class a;
    rand int b1, b2;
    constraint c1 { b1 inside {3, 10}; }
    constraint c2 { b2 inside {3, 10}; }
    constraint c3 { unique {b1, b2}; }
endclass

// 18.5.4, the example: single variables and a slice of an unpacked array
class unique_slice;
    rand byte a[5];
    rand byte b;
    rand byte excluded;
    constraint u { unique {b, a[2:3], excluded}; }
    constraint exclusion { excluded == 5; }
endclass

// 18.5.4: real variables, and a whole unpacked array of unpacked arrays
class unique_types;
    rand real r1, r2;
    rand int m[2][3];
    constraint c_real { unique {r1, r2}; }
    constraint c_array { unique {m}; }
endclass

// 18.5.4: groups with fewer than two members are legal
class unique_few;
    rand int x;
    rand int one[1];
    constraint c_one { unique {x}; }
    constraint c_one_element { unique {one}; }
endclass
