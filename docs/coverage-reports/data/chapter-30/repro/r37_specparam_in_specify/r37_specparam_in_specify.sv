module top (input a, output q);
  specify
    specparam tRise = 150, tFall = 200;
    specparam tSetup = 70;
    (a => q) = (tRise, tFall);
    $setup(a, posedge a, tSetup);
  endspecify
endmodule
