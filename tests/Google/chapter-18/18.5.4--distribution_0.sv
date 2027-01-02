// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: distribution_0
:description: distribution test
:tags: 18.5.4
*/

class a;
    rand int b;
    constraint c { b dist {3 := 1, 10 := 2}; }
endclass

// Legal distributions: real and integral items and ranges, items without a weight, an expression with one
// random variable, a soft distribution.
class d_legal;
    const real LOW = 0.7;
    rand real r;
    rand int i;
    int n;
    constraint c_real { r dist { 0 := 5, 1.5 := 2, [LOW:1.43] :/ 1 }; }
    constraint c_range { i dist { [100:102] := 1, [200:202] :/ 3 }; }
    constraint c_default_weight { i dist { 300, [400:402] }; }
    constraint c_expression { i + n dist { 1 := n }; }
    constraint c_soft { soft i dist { 2 :/ 4 }; }
endclass
