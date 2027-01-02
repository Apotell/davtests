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
:name: gen_item_module_item_err
:description: a timeunit declaration and a nested module declaration in generate blocks
:should_fail_because: module items that are not module_or_generate_items are not generate items
:tags: 27.3
*/

module m_tu;
  if (1) begin : g
    timeunit 1ns;
  end
endmodule

module m_nested;
  for (genvar i = 0; i < 2; i++) begin : g
    module inner;
    endmodule
  end
endmodule
