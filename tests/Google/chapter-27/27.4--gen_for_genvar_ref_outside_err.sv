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
:name: gen_for_genvar_ref_outside_err
:description: a genvar referenced outside a loop generate scheme
:should_fail_because: a genvar shall not be referenced anywhere other than in a loop generate scheme
:tags: 27.4
*/

module m;
  genvar i;
  int w;
  for (i = 0; i < 2; i = i + 1) begin : b
  end
  assign w = i;
endmodule
