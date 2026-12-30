// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: parameter_type
:description: parameter type tests
:tags: 6.20.3
*/
module top #(type T = real);

T num = 0.0;
endmodule

// 6.20.3: a type parameter may be restricted to an enum, struct, union or class type.
typedef enum {AB_A, AB_B} ab_t;
module restricted #(parameter type enum E = ab_t);
endmodule
