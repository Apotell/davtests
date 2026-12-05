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
:name: gen_case_no_default
:description: a case-generate with a list of item expressions and no default item
:tags: 27.5
*/

module m #(parameter int SEL = 5) ();
  case (SEL)
    1, 3, 5: begin : odd
      logic o;
    end
    2, 4: begin : even
      logic e;
    end
  endcase
endmodule
