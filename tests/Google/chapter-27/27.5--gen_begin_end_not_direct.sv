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
:name: gen_begin_end_not_direct
:description: begin-end around a nested if-generate creates a scope, so the inner block may reuse an outer name
:tags: 27.5
*/

module m #(parameter int P = 1, Q = 0) ();
  logic u1;
  if (P == 1) begin : outer
    if (Q == 0) begin : u1
      logic a;
    end
  end
endmodule
