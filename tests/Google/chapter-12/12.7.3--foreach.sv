// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: foreach_loop
:description: A module testing foreach loop
:tags: 12.7.3
*/
module foreach_tb ();
	string test [4] = '{"111", "222", "333", "444"};
	initial begin
		foreach(test[i])
			$display(i, test[i]);
	end
endmodule

// The type of a loop variable follows the array index, and a dimension can be skipped (IEEE 1800-2023 Sec 12.7.3).
module loop_variables;
	typedef enum { A, B } e_t;
	int fixed [4];
	int dynamic_array [];
	int by_string [string];
	int by_enum [e_t];
	bit [3:0][2:1] skipped [5:1][4];
	int x;
	initial begin
		foreach (fixed[i]) x = i;
		foreach (dynamic_array[i]) x = i;
		foreach (by_string[i]) x = by_string[i];
		foreach (by_enum[i]) x = by_enum[i];
		foreach (skipped[q, r, , s]) x = q + r + s;
		named: foreach (fixed[i]) x = i;
	end
endmodule
