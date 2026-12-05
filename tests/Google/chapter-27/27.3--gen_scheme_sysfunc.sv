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
:name: gen_scheme_sysfunc
:description: generate schemes built from constant system function calls
:tags: 27.3
*/

module m #(parameter int DEPTH = 8) ();
  logic [5:0] bus;
  if ($clog2(DEPTH) == 3) begin : g
    logic a;
  end
  for (genvar i = 0; i < $bits(bus); i++) begin : f
    logic b;
  end
endmodule
