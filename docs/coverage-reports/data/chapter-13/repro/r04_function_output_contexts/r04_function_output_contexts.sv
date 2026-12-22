module top;
  logic a, b, y, z, w, v;
  function logic fo(output logic o); o = 1; return 1; endfunction
  function automatic logic fc(const ref logic r); return r; endfunction
  assign y = fo(a);
  always @(fo(b)) z = 1;
  initial assign z = fo(b);
  assign w = fc(a);
  initial v = fo(a);
endmodule
