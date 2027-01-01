// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: for_loop
:description: A module testing for loop
:tags: 12.7.1
*/
module for_tb ();
	initial begin
		for (int i = 0; i < 256; i++)
			$display("%d", i);
	end
endmodule

// Lists in the initialization and the step, and omitted parts (IEEE 1800-2023 Sec 12.7.1).
module for_lists;
	int x, y;
	function void visit(int k);
	endfunction
	initial begin
		for (int i = 0, j = i + 1, byte b = 2; i < 4; i++, j--, b += 2) x = j;
		for (x = 0, y = 5; x < 4; x = x + 1, --y) ;
		for (int i = 0; i < 4; visit(i), i++) ;
		for (;;) break;
		named: for (int i = 0; i < 4; i++) x = i;
	end
endmodule
