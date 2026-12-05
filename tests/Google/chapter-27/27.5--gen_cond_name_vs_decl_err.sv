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
:name: gen_cond_name_vs_decl_err
:description: a conditional generate block that is not selected is named like a variable
:should_fail_because: a named generate block may not share its name with another declaration, even if it is not selected
:tags: 27.5
*/

module m;
  logic g;
  if (0) begin : g
    logic a;
  end
endmodule
