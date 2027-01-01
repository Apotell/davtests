// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: conditional_pattern
:description: A module testing pattern matching in conditional expressions
:tags: 12.6.3
*/
module case_tb ();

	typedef union tagged {
		struct {
			bit [3:0] val1, val2;
		} a;
		struct {
			bit [7:0] val1, val2;
		} b;
		struct {
			bit [15:0] val1, val2;
		} c;
	} u;

	u tmp;

	bit [3:0] val;

	initial begin
          val = tmp matches tagged a '{4'b01zx, .v} ? 1 : 2;
	end
endmodule

// A second clause in the predicate (IEEE 1800-2023 Sec 12.6.3).
module declared_conditional_pattern;
	typedef union tagged {
		void Invalid;
		int Valid;
	} VInt;
	VInt v;
	int w;
	initial begin
		w = v matches tagged Valid .n &&& (n > 0) ? n : 0;
	end
endmodule
