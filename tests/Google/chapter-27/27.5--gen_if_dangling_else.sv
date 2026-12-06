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
:name: gen_if_dangling_else
:description: an else after a directly nested if-generate belongs to the nearest if
:tags: 27.5
*/

module m #(parameter bit A = 1, B = 0) ();
  if (A)
    if (B) begin : x
      logic p;
    end
    else begin : y
      logic q;
    end
endmodule
