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
:name: gen_item_scope_err
:description: generate items that are not items of the enclosing module, interface or checker
:should_fail_because: a generate item must be an item of the kind of design element that holds it
:tags: 27.3
*/

module leaf;
endmodule

module m_ext;
  if (1) begin : g
    extern function int f(int a);
  end
endmodule

interface i_gate (input logic a);
  wire o;
  if (1) begin : g
    buf b1(o, a);
  end
endinterface

interface i_inst;
  for (genvar i = 0; i < 2; i++) begin : g
    leaf u();
  end
endinterface

checker c_net (logic a);
  if (1) begin : g
    wire w;
  end
endchecker
