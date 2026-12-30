// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: enum_value_inv
:description: Tests that tools diagnose invalid enum value assignments
:should_fail_because: If the integer value expression is a sized literal constant, it shall be an error if the size is different from the enum base type, even if the value is within the representable range.
:tags: 6.19
:runner_verilator_flags: -Werror-WIDTH
:type: simulation
*/
module top();
	// 6.19 says:
	// If the integer value expression is a sized literal constant, it shall
	// be an error if the size is different from the enum base type, even if
	// the value is within the representable range.
	enum logic [2:0] {
	  Global = 4'h2,
	  Local = 4'h3
	} myenum;
endmodule

// 6.19 also says the enumeration values shall be unique and within the range of
// the base type; an unassigned name takes the previous value plus one.
module values_inv();
	enum {a = 0, b = 7, c, d = 8} dup_implicit; // c is 8, so d repeats it
	enum {p = 1, q = 1} dup_explicit;
	enum bit [0:0] {r, s, t} out_implicit;      // t is 2
	enum bit [1:0] {u = 5} out_explicit;
	enum bit [1:0] {v = 3, w} out_increment;    // w is 4
endmodule

// 6.19: a type name denoting an integer atom type cannot take a packed dimension as a base type,
// and an enum value cannot hold a hierarchical name.
module bases_inv();
	typedef int ti_t;
	parameter int K = 4;
	enum ti_t [3:0] {x0, x1} bad_dim;
	enum {h0 = bases_inv.K} hier_value;
endmodule
