module top;
  import "DPI-C" pure function real sin(input real x);
  import "DPI-C" context task ct(input int a);
  import "DPI-C" function void oa(input int a[]);
  import "DPI-C" my_name = function int named(input byte b);
  function int ef(input int a);
    return a;
  endfunction
  export "DPI-C" function ef;
endmodule
