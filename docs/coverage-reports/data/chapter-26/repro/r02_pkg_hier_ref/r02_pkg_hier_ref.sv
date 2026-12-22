module top;
  int s;
endmodule
package p;
  int own;
  function int f();
    return own;          // 7 legal: created within the package
  endfunction
  function int h();
    return top.s;        // 10 illegal: hierarchical reference out of the package
  endfunction
endpackage
