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
:name: gen_block_param_localparam
:description: parameters declared in generate blocks are treated as localparams
:tags: 27.2
*/

module m #(parameter int W = 2) ();
  if (W > 1) begin : g
    parameter int P = 4;
    localparam int Q = P + 1;
  end
  for (genvar i = 0; i < W; i++) begin : f
    parameter int R = 7;
  end
endmodule
