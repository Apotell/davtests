// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: enum_anon
:description: anonymous enum tests
:tags: 6.19
*/
module top();
	enum {a, b, c} val;
endmodule

// 6.19: the base type may be an integer atom type, an integer vector type with a packed dimension,
// or a type name denoting either (an integer vector type name may take a packed dimension); a packed
// dimension may also follow the braces.
module enum_bases();
	typedef bit [2:0] t3_t;
	typedef int ti_t;
	enum logic [1:0] {L0, L1} e_logic;
	enum byte signed {B0 = -1, B1} e_byte;
	enum t3_t {T0, T1} e_t3;
	enum ti_t {I0, I1} e_ti;
	enum t3_t [1:0] {V0, V1} e_t3_dim;
	enum {P0, P1} [1:0] e_packed;
endmodule
