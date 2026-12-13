module ADD_SUB(
  input            clk,
  input [7:0]      a0,
  input [7:0]      b0,
  input            doAdd0,
  output reg [8:0] result0
);

  always @ (posedge clk)
    begin
      if (doAdd0)
        result0 <= a0 + b0;
      else
        result0 <= a0 - b0;
    end

endmodule: ADD_SUB

interface add_sub_if(
  input bit clk,
  input [7:0] a,
  input [7:0] b,
  input       doAdd,
  input [8:0] result
);

  clocking cb @(posedge clk);
    output    a;
    output    b;
    output    doAdd;
    input     result;
  endclocking

endinterface: add_sub_if

bind ADD_SUB add_sub_if add_sub_if0(
  .clk(clk),
  .a(a0),
  .b(b0),
  .doAdd(doAdd0),
  .result(result0)
);

parameter logic [7:0] UNIT_W = 8'd8;

module TGT(input logic [7:0] d);
endmodule: TGT

interface chk(input logic [7:0] x, input logic [7:0] w);
endinterface: chk

module binder;
  localparam logic [7:0] UNIT_W = 8'd4;
  bind TGT chk chk0(.x(d), .w(UNIT_W));
endmodule: binder