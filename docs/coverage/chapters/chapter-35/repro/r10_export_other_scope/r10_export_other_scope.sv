package p;
  function int pf();
    return 1;
  endfunction
endpackage
module top;
  import p::*;
  export "DPI-C" function pf;
endmodule
