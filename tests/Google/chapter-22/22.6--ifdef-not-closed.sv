/*
:name: 22.6--ifdef-not-closed
:description: `ifdef with no `endif before the end of the file
:tags: 22.6
*/

// Syntax 22-5 (22.6): a conditional_compilation_directive ends with `endif.
// The `ifdef below is still open at the end of the file.

module top;
endmodule

`ifdef A
module a;
endmodule
