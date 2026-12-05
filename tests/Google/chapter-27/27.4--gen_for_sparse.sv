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
:name: gen_for_sparse
:description: a loop generate scheme whose genvar values are 1, 2, 4 and 8
:tags: 27.4
*/

module m;
  genvar i;
  for (i = 1; i < 16; i = i * 2) begin : pow
    logic v;
  end
  logic x;
  assign x = pow[8].v;
endmodule
