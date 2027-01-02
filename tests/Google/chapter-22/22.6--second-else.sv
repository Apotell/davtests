/*
:name: 22.6--second-else
:description: two `else directives in one `ifdef
:tags: 22.6
*/

// Syntax 22-5 (22.6): a conditional_compilation_directive has at most one
// `else ( [ `else block_of_text ] ) before its `endif. The second `else below
// is not allowed.

`ifdef A
module a;
endmodule
`else
module b;
endmodule
`else
module c;
endmodule
`endif

module top;
endmodule
