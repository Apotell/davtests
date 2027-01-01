// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: function_fork_valid
:description: function valid fork test
:tags: 13.4.4
:type: simulation parsing
*/
module top();

function int fun(int val);
	fork
		$display("abc");
		$display("def");
	join_none
	return val + 2;
endfunction

initial
	$display("$d", fun(2));

endmodule

// A fork-join_none in a function can hold every statement of a task (IEEE 1800-2023 Sec 13.4.4).
module background;
	event e;
	int a;
	task t();
		#1;
	endtask
	function void spawn();
		fork
			#1 a = 1;
			@(e);
			wait (a == 1);
			t();
		join_none
	endfunction
endmodule
