// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: task
:description: task test
:tags: 13.3 13.5.3 13.5.4
:type: simulation parsing
*/
module top();

task mytask;
	$display(":assert: True");
endtask

initial 
	mytask;

endmodule

// Directions, types and arrays in formal arguments, and a return (IEEE 1800-2023 Sec 13.3).
module task_arguments;
	task automatic types(a, int b, c, output d, logic [15:0] e, f, ref g);
	endtask
	task arrays(input [3:0][7:0] a, b[3:0], output [3:0][7:0] y[1:0]);
	endtask
	task body;
		input a;
		output b;
		inout c;
	endtask
	task early(int a);
		if (a) return;
		$display(a);
	endtask
endmodule

// Arguments bound by name, omitted or left empty (IEEE 1800-2023 Sec 13.5.3, 13.5.4).
module call_arguments;
	int x;
	function int fun(int j = 1, string s = "no");
		return j;
	endfunction
	task automatic read(int j = 0, int k, int data = 1);
	endtask
	initial begin
		x = fun(.j(2), .s("yes"));
		x = fun(.s("yes"), .j(2));
		x = fun(2, .s("yes"));
		x = fun(.s("yes"));
		x = fun(.s(), .j());
		x = fun();
		read(, 5);
		read(, 5, 7);
	end
endmodule

// A default is evaluated where the subroutine is declared (IEEE 1800-2023 Sec 13.5.3).
module default_scope;
	logic a;
	task t1(output o = a);
	endtask
endmodule
module default_caller;
	logic a;
	initial default_scope.t1();
endmodule
