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
:name: gen_for_genvar_undeclared_err
:description: a loop generate scheme whose index is never declared
:should_fail_because: the loop index shall be declared in a genvar declaration prior to its use
:tags: 27.4
*/

module m;
  for (k = 0; k < 2; k = k + 1) begin : b
  end
endmodule
