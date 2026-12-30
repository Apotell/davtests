// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: logic_vector
:description: logic vector tests
:tags: 6.9.1
*/
module top();
	logic [15:0] a;
endmodule

// 6.9: reg, logic and bit without a range are 1 bit wide. 6.9.1: the bounds may be negative or
// ascending, a vector may be signed, and vectors of at least 65536 bits are supported.
module vector_forms();
	logic a;
	bit b;
	reg r;
	logic [-1:4] neg;
	logic signed [3:0] sr;
	logic [65535:0] big;
endmodule

// 6.11: widths, 2-state and 4-state, and the default signedness of the integer types.
module integer_types();
	shortint si;
	int i;
	longint li;
	byte by;
	integer ig;
	time t;
	bit [3:0] bv;
	logic [3:0] lv;
	reg [3:0] rv;
	int unsigned ui;
	int signed ss;
endmodule
