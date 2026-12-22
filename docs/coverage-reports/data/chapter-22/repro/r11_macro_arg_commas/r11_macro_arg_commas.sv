`define ONE(a) a
module m;
  function automatic int add(int x, int y);
    return x + y;
  endfunction
  localparam int P = `ONE(1 + 2);
  localparam int Q = `ONE(add(1, 2));
  localparam logic [7:0] B = `ONE({4'd1, 4'd2});
  localparam string S = `ONE("x,y");
endmodule
