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
:name: gen_direct_nesting_name_err
:description: a directly nested generate block is named like a declaration of the enclosing scope
:should_fail_because: the blocks of a directly nested construct belong to the outer construct, so u1 conflicts with the variable u1
:tags: 27.5
*/

module m #(parameter int P = 1, Q = 0) ();
  logic u1;
  if (P == 1)
    if (Q == 0) begin : u1
      logic a;
    end
endmodule
