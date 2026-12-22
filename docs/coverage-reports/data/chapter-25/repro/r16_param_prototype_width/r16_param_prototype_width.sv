interface lit_bus;
  modport initiator (import task Read(input logic [7:0] raddr));
  task Read(input logic [3:0] raddr);  // 3 illegal: literal prototype [7:0] (control: reported)
  endtask
endinterface
interface par_bus #(AWIDTH = 8);
  modport initiator (import task Read(input logic [AWIDTH-1:0] raddr));
  task Read(input logic [3:0] raddr);  // 8 illegal: AWIDTH is 8, so the prototype is [7:0]
  endtask
endinterface
module top;
  lit_bus lb();
  par_bus pb();
endmodule
