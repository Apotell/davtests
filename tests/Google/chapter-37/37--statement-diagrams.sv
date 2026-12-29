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

/*
:name: statement_diagrams
:description: procedural statement objects of the VPI object model
:tags: 37.64 37.65 37.66 37.67 37.68 37.69 37.70 37.71 37.72 37.74 37.75 37.77 37.78 37.79
*/

module top(input logic clk, input logic rst);
  logic [3:0] q;
  logic [3:0] arr [4];
  wire w;
  always @(posedge clk) begin
    q <= q + 1;
    #5 q = 0;
    repeat (2) @(negedge clk);
    q = repeat (3) @(posedge clk) 4'd1;
    while (q < 4) q++;
    wait (rst) q = 1;
    forever disable fork;
    if (rst) q = 0; else q = 1;
    if (q == 2) q = 3;
    case (q)
      4'd0: q = 1;
      4'd1, 4'd2: q = 2;
      default: q = 3;
    endcase
    for (int j = 0; j < 4; j++) q = j;
    do q--; while (q > 0);
    foreach (arr[k]) arr[k] = 0;
    begin : blk2
      disable blk2;
    end
    assign q = 4'd5;
    deassign q;
    force w = 1'b1;
    release w;
  end
  function int f(int a);
    return a + 1;
  endfunction
endmodule
