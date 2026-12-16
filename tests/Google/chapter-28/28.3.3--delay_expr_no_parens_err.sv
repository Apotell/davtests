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
:name: delay_expr_no_parens_err
:description: an expression delay of an and gate written without parentheses
:should_fail_because: a delay given by an expression shall be enclosed in parentheses; only a single delay_value may follow # directly
:tags: 28.3.3 28.16
*/

module top;
  parameter P = 3;
  wire o, a, b;
  and #P + 1 g(o, a, b);  // ERR
endmodule
