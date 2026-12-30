// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: enum_num
:description: enum num method tests
:tags: 6.19.5.5
*/
module top();
	typedef enum {a, b, c, d} e;

	initial begin
		e val = a;
		int n = val.num();
	end
endmodule

// 6.19.5.7: the standard's example of iterating over an enumeration with its methods.
module iterate();
	typedef enum { red, green, blue, yellow } Colors;
	Colors c = c.first;
	initial forever begin
		$display( "%s : %d\n", c.name, c );
		if( c == c.last ) break;
		c = c.next;
	end
endmodule
