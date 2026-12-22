interface bus_if;
  logic req;
  logic ack;
endinterface
module top (bus_if bi, input a, output q);
  specify
    (bi.req => q) = 1;                             // 4 interface port as source
    (a => bi.ack) = 2;                             // 5 interface port as destination
  endspecify
endmodule
