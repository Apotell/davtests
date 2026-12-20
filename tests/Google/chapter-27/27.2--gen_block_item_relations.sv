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
:name: gen_block_item_relations
:description: the items of a generate block are listed by kind, each once
:tags: 27.2 27.4
*/

module m(input logic clk, a, output logic y, output wire z);
  genvar i;
  for (i = 0; i < 2; i++) begin : g
    wire w;
    assign w = a;
    and u1 (z, w, a);
    always @(posedge clk) y <= w;
    sub s (.x(w));
    if (i == 0) begin : inner
    end
  end
endmodule

module sub(input logic x);
endmodule
