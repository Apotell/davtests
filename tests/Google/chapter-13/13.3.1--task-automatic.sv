// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: task_automatic
:description: automatic task test
:tags: 13.3.1 13.4.2
:type: simulation parsing
*/
module top();

task automatic mytask;
	int a = 0;
	a++;
	$display(":assert:(%d == 1)", a);
endtask

initial begin
   mytask;
   mytask;
   mytask;
   mytask;
end

endmodule

// Lifetimes that come from the enclosing scope, and local variables that differ (IEEE 1800-2023 Sec 13.3.1, 13.4.2).
module static_module;
	task t();
		int a;
		automatic int b = 1;
	endtask
	function void f();
		int a;
		automatic int b = 1;
	endfunction
endmodule
interface static_interface;
	task t(); endtask
	function void f(); endfunction
endinterface
package static_package;
	task t(); endtask
	function void f(); endfunction
endpackage
program static_program;
	task t(); endtask
	function void f(); endfunction
endprogram
module automatic automatic_module;
	task t();
		int a;
		static int b = 1;
	endtask
	function void f();
		int a;
		static int b = 1;
	endfunction
endmodule
interface automatic automatic_interface;
	task t(); endtask
	function void f(); endfunction
endinterface
package automatic automatic_package;
	task t(); endtask
	function void f(); endfunction
endpackage
program automatic automatic_program;
	task t(); endtask
	function void f(); endfunction
endprogram
class automatic_class;
	task t(); endtask
	function void f(); endfunction
endclass
