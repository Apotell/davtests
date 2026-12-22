interface simple_bus;
  modport initiator (import task Read(input logic [7:0] raddr));
  task Read(input logic [7:0] addr);   // 3 illegal: formal name differs from the prototype
  endtask
endinterface
interface good_bus;
  modport initiator (import task Read(input logic [7:0] raddr));
  task Read(input logic [7:0] raddr);  // 8 control: same name
  endtask
endinterface
module top;
  simple_bus sb();
  good_bus gb();
endmodule
