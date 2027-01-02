// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: function
:description: function test
:tags: 13.3 13.4 13.5.2
:type: simulation parsing
*/
module top();

function int test(int val);
	return val + 1;
endfunction

initial
	$display(":assert: (%d == 2)", test(1));

endmodule

// Implicit return types and a function with no statements (IEEE 1800-2023 Sec 13.4).
module function_types;
	function [15:0] ranged(input [7:0] x, y);
		ranged = x * y;
	endfunction
	function signed [3:0] signed_range();
		return 1;
	endfunction
	function scalar();
		return 1;
	endfunction
	function int empty();
	endfunction
endmodule

// A const ref argument is legal outside a procedural statement (IEEE 1800-2023 Sec 13.4).
module const_ref_call;
	wire w;
	logic a;
	function automatic logic same(const ref logic r);
		return r;
	endfunction
	assign w = same(a);
endmodule

// A prototype can omit the name of an argument (IEEE 1800-2023 Sec 13.3).
virtual class prototype;
	pure virtual function void f(int);
endclass
