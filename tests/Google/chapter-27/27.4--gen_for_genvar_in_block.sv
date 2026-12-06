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
:name: gen_for_genvar_in_block
:description: a genvar declared inside a generate block is the index of a nested loop
:tags: 27.4
*/

module m;
  if (1) begin : g
    genvar j;
    for (j = 0; j < 3; j = j + 1) begin : h
      logic v;
    end
  end
endmodule
