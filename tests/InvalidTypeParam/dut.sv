interface Interface;
    parameter type P;
    P x;
endinterface
module top;
    Interface #(1) intf();
    Interface #(.P(2)) n();
    Interface #(.P(4 + 1)) o();
    Interface #(.P($bits(int))) b();
endmodule
