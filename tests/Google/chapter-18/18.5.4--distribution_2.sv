// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: distribution_2
:description: distribution test
:should_fail_because: distribution shall not be applied to randc variables
:tags: 18.5.4
:type: simulation
*/

class a;
    randc int b;
    constraint c { b dist {3 := 0, 10 := 5}; }
endclass

// A range of real values needs :/ and a weight; a dist expression needs a random variable.
class d_limits;
    rand real r;
    int n;
    constraint c_real_equal { r dist { [1.0:2.0] := 1 }; }
    constraint c_real_no_weight { r dist { [1.0:2.0] }; }
    constraint c_state { n dist { 1 := 1, 2 := 1 }; }
    constraint c_state_expression { n + 1 dist { 1 := 1, 2 := 1 }; }
endclass

// The default specification: legal with :/, once.
class d_default;
    rand int i;
    constraint c_default { i dist { [1:3] :/ 3, default :/ 1 }; }
    constraint c_default_equal { i dist { [1:3] :/ 3, default := 1 }; }
    constraint c_default_no_weight { i dist { [1:3] :/ 3, default }; }
    constraint c_default_twice { i dist { default :/ 1, 5 := 1, default :/ 2 }; }
endclass

// Legal tolerance ranges, relative and absolute.
class d_tolerance;
    rand real r;
    constraint c_relative { r dist { [3.3 +%- 1.0] :/ 13 }; }
    constraint c_absolute { r dist { [3.3 +/- 1.0] :/ 14 }; }
endclass
