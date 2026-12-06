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
:name: gen_for_implicit_localparam
:description: inside a loop generate block the loop index names the implicit localparam
:tags: 27.4
*/

module m;
  genvar i;
  logic [3:0] w;
  for (i = 0; i < 4; i = i + 1) begin : blk
    localparam int K = i;
    assign w[i] = 1'b0;
  end
  logic [31:0] L;
  assign L = blk[2].i;
endmodule
