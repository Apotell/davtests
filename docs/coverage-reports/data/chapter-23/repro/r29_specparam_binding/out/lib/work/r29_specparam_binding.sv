module m(input a, output b);
  specparam tRise = 5;
  specify
    specparam tFall = 6;
    (a => b) = (tRise, tFall);
  endspecify
  assign b = a;
endmodule
