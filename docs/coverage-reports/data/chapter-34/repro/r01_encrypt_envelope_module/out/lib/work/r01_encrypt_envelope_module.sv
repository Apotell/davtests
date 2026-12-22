`pragma protect begin
module m; wire w; endmodule
`pragma protect end
module top; m u(); endmodule
