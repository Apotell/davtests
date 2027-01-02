// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: clocking_block_signals
:description: clocking block with signals test
:should_fail_because: assigning to net from procedural context
:type: simulation
:tags: 14.3
*/
module top(input clk, input a, output b, output c);

clocking ck1 @(posedge clk);
	default input #10ns output #5ns;
	input a;
	output b;
	output #3ns c;
endclocking

always_ff @(posedge clk) begin
	b <= a;
	c <= a;
end

endmodule

// Clocking rules of IEEE 1800-2023 14.3 and 14.5, in a module of their own so that
// module top above keeps its ports, clockvars and line numbers.
module clocking_rules(input clk);
	parameter int P = 2;
	int n = 1;
	logic a, b, c, d;
	logic [7:0] v;

clocking ck2 @(posedge clk);
	input #(n) a;          // illegal: a skew shall be a constant expression (14.3, 14.4)
	input #(-2) b;         // illegal: a skew shall be non-negative (14.3)
	input #P c;            // legal: a parameter is a constant skew (14.4)
	input nosuch;          // illegal: names no signal in the enclosing scope (14.3)
	output o1 = v[3:0];    // legal: a slice of a signal (14.5)
endclocking

clocking @(posedge clk);   // illegal: only a default clocking may be unnamed (14.3)
	input d;
endclocking

endmodule
