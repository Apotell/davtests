// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: real_idx
:description: real indexing tests
:should_fail_because: it is illegal to do bit select on real data type
:tags: 6.12
:type: simulation
*/
module top();
	real a = 0.5;
	wire b;

	assign b = a[2];
endmodule

module top_sel();
	real a = 0.5;
	shortreal s = 0.5;
	realtime t = 0.5;
	wire [1:0] c;
	wire d, e;

	assign c = a[1:0];
	assign d = s[0];
	assign e = t[0];
endmodule
