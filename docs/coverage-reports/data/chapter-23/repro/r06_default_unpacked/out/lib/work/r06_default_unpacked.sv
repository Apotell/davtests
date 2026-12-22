module ok(input logic [1:0] a = 2'b00);
endmodule
module bad(input logic a [1:0] = '{1'b0, 1'b0});
endmodule
