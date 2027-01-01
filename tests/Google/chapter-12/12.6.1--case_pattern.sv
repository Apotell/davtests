// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: case_pattern
:description: A module testing pattern matching in case statements
:tags: 12.6 12.6.1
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

	initial case (v) matches
		tagged a '{.v, 0} : $display("a %d", v);
		tagged a '{.v1, .v2} : $display("a %d %d", v1, v2);
		tagged b '{.v1, .v2} : $display("b %d %d", v1, v2);
		tagged c '{0, .v} : $display("c %d", v);
	endcase
endmodule

// Qualifiers, filter expressions and named members in patterns (IEEE 1800-2023 Sec 12.6, 12.6.1).
module declared_patterns;
	typedef union tagged {
		void Invalid;
		int Valid;
	} VInt;
	struct { bit [4:0] reg1, reg2, regd; } add;
	VInt v;
	int w;
	initial begin
		unique case (v) matches tagged Invalid: w = 0; tagged Valid .n: w = 1; endcase
		priority case (v) matches tagged Invalid: w = 0; tagged Valid .n: w = 1; endcase
		unique casez (v) matches tagged Invalid: w = 0; tagged Valid .n: w = 1; endcase
		priority casex (v) matches tagged Invalid: w = 0; tagged Valid .n: w = 1; endcase
		case (v) matches tagged Valid .n &&& (n > 0): w = n; endcase
		case (add) matches '{reg2: .r2, reg1: .r1}: w = 1; endcase
	end
endmodule
