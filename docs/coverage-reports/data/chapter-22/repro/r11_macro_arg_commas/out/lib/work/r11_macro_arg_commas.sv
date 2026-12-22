
module m;
  function automatic int add(int x, int y);
    return x + y;
  endfunction
  localparam int P = 1 + 2;
  localparam int Q = add(1, 2);
  localparam logic [7:0] B = {4'd1, 4'd2};
  localparam string S = "x,y";
endmodule
