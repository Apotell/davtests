// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: named_event_wait
:description: Wait for a named event
:tags: 15.5
:top_module: top
*/



module inner();
	initial 
		@top.e;
endmodule


module top();

event e;

initial begin
	@ e;
end

endmodule

class foo;

	event e;
	
	task wait_e();
		@e;
	endtask;

endclass

// Comparing event variables (IEEE 1800-2023 15.5.5.3), in a module of its own so that
// the modules and class above keep their line numbers.
module event_compare();
	event e1, e2;
	bit b;
	int i;

initial begin
	b = (e1 == e2);    // legal: equality with another event
	b = (e1 != null);  // legal: inequality with null
	b = (e1 === e2);   // legal: case equality with another event
	b = (e1 !== null); // legal: case inequality with null
	if (e1) b = 1;     // legal: Boolean test, 0 if e1 is null and 1 otherwise
	b = (e1 < e2);     // illegal: not one of the operators allowed on events
	i = e1 + 1;        // illegal: not one of the operators allowed on events (6.17)
end

endmodule
