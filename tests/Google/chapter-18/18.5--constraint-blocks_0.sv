// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: constraint_blocks_0
:description: constraint blocks test
:tags: 18.5
*/

class a;
    rand int b;
    constraint c { b == 0; }
endclass

// The name of a constraint block is unique within its class only: c is also in class a.
class a_names;
    rand int b;
    int n;
    constraint c { b == n + 1; }
    constraint c_range { b > 0; b < 9; }
endclass
