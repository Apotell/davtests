/*
 Copyright 2020 Apotell

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

 http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License.
*/

/*
:name: gen_case_adder
:description: LRM 27.5 Example 3, a case-generate that picks an adder by width; Example 4, the memory module dimm: a case-generate on a concatenation with a loop block and a task
:tags: 27.5
*/

module adder_1bit (output co, sum, input a, b, ci); endmodule
module adder_2bit (output co, output [1:0] sum, input [1:0] a, b, input ci); endmodule
module adder_cla #(parameter W = 4)
  (output co, output [W-1:0] sum, input [W-1:0] a, b, input ci); endmodule

module adder_top #(parameter WIDTH = 4)
  (output co, output [WIDTH-1:0] sum, input [WIDTH-1:0] a, b, input ci);
  generate
    case (WIDTH)
      1: begin: adder
        adder_1bit x1(co, sum, a, b, ci);
      end
      2: begin: adder
        adder_2bit x1(co, sum, a, b, ci);
      end
      default:
        begin: adder
          adder_cla #(WIDTH) x1(co, sum, a, b, ci);
        end
    endcase
  endgenerate
endmodule

// LRM 27.5 Example 4, the memory module dimm
module sms_08b216t0 (input clk, csb, cke, ba, input [10:0] addr, input rasb, casb, web,
                     input udqm, ldqm, inout [15:0] dqi, input [4:0] dev_id);
  task read_mem;
    input [31:0] address;
    output [15:0] data;
    data = dqi;
  endtask
endmodule

module dimm(addr, ba, rasx, casx, csx, wex, cke, clk, dqm, data, dev_id);
  parameter [31:0] MEM_WIDTH = 16, MEM_SIZE = 8; // in mbytes
  input [10:0] addr;
  input ba, rasx, casx, csx, wex, cke, clk;
  input [ 7:0] dqm;
  inout [63:0] data;
  input [ 4:0] dev_id;
  genvar i;
  case ({MEM_SIZE, MEM_WIDTH})
    {32'd8, 32'd16}: // 8Meg x 16 bits wide
    begin: memory
      for (i=0; i<4; i=i+1) begin:word16
        sms_08b216t0 p(.clk(clk), .csb(csx), .cke(cke),.ba(ba),
          .addr(addr), .rasb(rasx), .casb(casx),
          .web(wex), .udqm(dqm[2*i+1]), .ldqm(dqm[2*i]),
          .dqi(data[15+16*i:16*i]), .dev_id(dev_id));
      end
      task read_mem;
        input [31:0] address;
        output [63:0] data;
        begin // call read_mem in sms module
          word16[3].p.read_mem(address, data[63:48]);
          word16[2].p.read_mem(address, data[47:32]);
          word16[1].p.read_mem(address, data[31:16]);
          word16[0].p.read_mem(address, data[15: 0]);
        end
      endtask
    end
  endcase
endmodule
