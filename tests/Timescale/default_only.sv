// No design element has any time information of its own, so every one of
// them takes the default time unit and precision (IEEE 1800-2023 Sec 3.14.2.3
// rule d, or rule a for the nested module). Compiled with -timescale=1ns/1ps.

module m_none;
endmodule

module m_outer;
  module m_inner;
  endmodule
endmodule

package p_none;
endpackage

interface i_none;
endinterface

program pr_none;
endprogram
