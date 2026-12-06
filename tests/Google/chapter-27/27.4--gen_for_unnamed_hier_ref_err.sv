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
:name: gen_for_unnamed_hier_ref_err
:description: a hierarchical reference into an unnamed loop generate block
:should_fail_because: declarations in an unnamed generate block cannot be referenced using hierarchical names from outside it
:tags: 27.4
*/

module m;
  genvar i;
  for (i = 0; i < 2; i = i + 1)
    logic v;
  logic x;
  assign x = genblk1[0].v;
endmodule
