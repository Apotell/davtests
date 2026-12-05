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
:name: gen_for_iteration_forms
:description: the genvar_iteration forms: assignment operators, prefix and postfix increment/decrement
:tags: 27.4
*/

module m;
  genvar a, b, c, d, e;
  for (a = 0; a < 4; a = a + 2) begin : ga end
  for (b = 0; b < 4; b += 1) begin : gb end
  for (c = 0; c < 4; ++c) begin : gc end
  for (d = 3; d > 0; d--) begin : gd end
  for (e = 8; e > 1; e >>= 1) begin : ge end
endmodule
