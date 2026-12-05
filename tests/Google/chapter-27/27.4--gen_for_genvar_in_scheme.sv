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
:name: gen_for_genvar_in_scheme
:description: a genvar declared inside the loop generate scheme
:tags: 27.4
*/

module m;
  logic [1:0] w;
  for (genvar j = 0; j < 2; j++) begin : b
    assign w[j] = 1'b1;
  end
endmodule
