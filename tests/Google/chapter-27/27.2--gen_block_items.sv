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
:name: gen_block_items
:description: a generate block holds module items of many kinds
:tags: 27.2
*/

module leaf;
endmodule

module m;
  if (1) begin : g
    wire n;
    logic v, u;
    assign n = 1'b0;
    always_comb v = n;
    initial u = 1'b1;
    function automatic int f(int a);
      return a + 1;
    endfunction
    leaf ul ();
    if (1) begin : inner
      logic w;
    end
  end
endmodule
