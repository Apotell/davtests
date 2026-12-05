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
:name: gen_else_if_chain
:description: an if / else if / else if / else generate chain whose blocks are all named impl
:tags: 27.5
*/

module m #(parameter int MODE = 2) (input logic a, b, output logic y);
  if (MODE == 0) begin : impl
    assign y = a & b;
  end
  else if (MODE == 1) begin : impl
    assign y = a | b;
  end
  else if (MODE == 2) begin : impl
    assign y = a ^ b;
  end
  else begin : impl
    assign y = 1'b0;
  end
endmodule
