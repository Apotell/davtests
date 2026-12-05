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
:name: gen_cond_name_other_construct_err
:description: two different conditional generate constructs name their blocks g
:should_fail_because: a named generate block may not share its name with a block of another generate construct in the same scope
:tags: 27.5
*/

module m #(parameter int P = 0) ();
  if (P == 0) begin : g
    logic a;
  end
  if (P == 1) begin : g
    logic b;
  end
endmodule
