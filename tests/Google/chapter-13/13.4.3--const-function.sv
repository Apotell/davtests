// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: const_function
:description: const function test
:tags: 13.4.3 13.8
:type: simulation parsing
*/
module top();

localparam a = fun(3);

function int fun(int val);
	return val + 1;
endfunction

initial
	$display(":assert: (%d == 4)", a);

endmodule

// Parameterized subroutines are static methods of a parameterized class (IEEE 1800-2023 Sec 13.8).
virtual class coder #(parameter W = 2);
	static function logic [W-1:0] invert(input logic [W-1:0] in);
		return ~in;
	endfunction
	static task show(input logic [W-1:0] in);
	endtask
endclass
module parameterized_calls;
	logic [7:0] a, b;
	assign a = coder#(8)::invert(b);
	initial coder#(8)::show(a);
endmodule
