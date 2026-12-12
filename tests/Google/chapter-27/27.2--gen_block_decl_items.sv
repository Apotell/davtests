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
:name: gen_block_decl_items
:description: a generate block holds typedef, class, task, covergroup, property, assertion and genvar declarations
:tags: 27.2
*/

module m (input logic clk, input logic a);
  if (1) begin : g
    typedef logic [3:0] nib_t;
    nib_t n;
    class C;
      int x;
    endclass
    task automatic t(input int v);
      n = v[3:0];
    endtask
    covergroup cg @(posedge clk);
      coverpoint n;
    endgroup
    property p_a;
      @(posedge clk) a |-> ##1 a;
    endproperty
    ap: assert property (p_a);
    genvar k;
    for (k = 0; k < 2; k++) begin : inner
      logic z;
    end
  end
endmodule

// A let declaration is an assertion_item_declaration, so it is a generate item too.
module m_let;
  if (1) begin : gl
    let inc(x) = x + 1;
  end
endmodule
