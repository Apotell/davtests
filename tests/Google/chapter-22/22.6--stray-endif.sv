/*
:name: 22.6--stray-endif
:description: `endif with no open conditional compilation directive
:tags: 22.6
*/

// Syntax 22-5 (22.6): `endif only closes a conditional_compilation_directive
// that `ifdef or `ifndef opened. The `endif below closes nothing.

module top;
endmodule
`endif
