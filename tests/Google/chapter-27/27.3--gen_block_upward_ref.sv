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
:name: gen_block_upward_ref
:description: generate block items refer directly to declarations of the enclosing module
:tags: 27.3
*/

module m #(parameter int W = 4) (input logic [W-1:0] d);
  logic [W-1:0] q;
  wire en;
  function automatic logic [W-1:0] inv(logic [W-1:0] x);
    return ~x;
  endfunction
  if (W > 2) begin : g
    logic [W-1:0] r;
    assign r = inv(d);
    always_comb q = en ? r : d;
  end
endmodule
