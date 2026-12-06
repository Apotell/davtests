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
:name: gen_scheme_nonconst_err
:description: generate schemes that use a variable
:should_fail_because: all expressions in generate schemes shall be constant expressions
:tags: 27.3
*/

module m (input logic s);
  int n = 2;
  if (s) begin : g
    logic a;
  end
  for (genvar i = 0; i < n; i++) begin : f
    logic b;
  end
endmodule
