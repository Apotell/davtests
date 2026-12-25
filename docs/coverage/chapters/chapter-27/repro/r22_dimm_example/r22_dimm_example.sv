module sms_08b216t0 (input clk);
  task read_mem(input [31:0] address, output [15:0] data);
  endtask
endmodule
module dimm (input clk);
  parameter [31:0] MEM_WIDTH = 16, MEM_SIZE = 8;
  genvar i;
  case ({MEM_SIZE, MEM_WIDTH})
    {32'd8, 32'd16}:
      begin : memory
        for (i = 0; i < 4; i = i + 1) begin : word16
          sms_08b216t0 p (.clk(clk));
        end
        task read_mem;
          input [31:0] address;
          output [63:0] data;
          begin
            word16[3].p.read_mem(address, data[63:48]);
          end
        endtask
      end
  endcase
endmodule
