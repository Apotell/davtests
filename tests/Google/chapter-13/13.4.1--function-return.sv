// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: function_return
:description: function return value test
:tags: 13.4.1
:type: simulation parsing
*/
module top();

function int add(int a, int b);
	return a + b;
endfunction

initial
	$display(":assert: (%d == 90)", add(30, 60));

endmodule

// The name of a function, inside it, outside it, and in a call (IEEE 1800-2023 Sec 13.4.1).
module return_members;
	typedef struct { int a; int b; } s_t;
	class A;
		int member = 1;
	endclass
	A object;
	int x;
	function s_t pair();
		int count;
		pair.a = 1;
	endfunction
	function A F;
		int member;
		object = new();
		return object;
	endfunction
	initial begin
		x = pair().b;
		x = F().member;
		x = F.member;
		x = pair.count;
	end
endmodule

// The implicit variable of a class method (IEEE 1800-2023 Sec 13.4.1).
class implicit_variable;
	function logic [3:0] onehot(int i);
		onehot = '0;
		onehot[i] = 1'b1;
	endfunction
endclass

// The result of a call is a variable, so calls can be chained (IEEE 1800-2023 Sec 13.4.1).
module chained_calls;
	class Node;
		int value;
		function Node next();
			return this;
		endfunction
		function int get();
			return value;
		endfunction
	endclass
	Node node;
	int x;
	function Node first();
		return node;
	endfunction
	initial x = first().next().get();
endmodule
