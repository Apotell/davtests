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
:name: gen_for_hier_ref
:description: a hierarchical reference into one instance of a named generate block array
:tags: 27.4
*/

module m;
  genvar i;
  for (i = 0; i < 6; i = i + 2) begin : blk
    logic v;
  end
  logic x;
  assign x = blk[4].v;
endmodule
