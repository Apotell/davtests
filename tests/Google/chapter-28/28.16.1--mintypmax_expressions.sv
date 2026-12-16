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
:name: mintypmax_expressions
:description: min:typ:max delays whose values are operator expressions, in no particular order
:tags: 28.16.1 6.7 10.3.3
*/

// Checks in this file:
//   CHK1: a net delay of three operator expressions
//   CHK2: an assignment delay whose minimum is larger than its maximum
//   CHK3: gate rise and fall delays of mixed expressions

module top;
  parameter P = 2;
  wire a, b, w2, o;
  // CHK1
  wire #(P + 1:P * 2:P << 2) w1;
  // CHK2
  assign #(9:P:1) w2 = a;
  // CHK3
  and #(P - 1:P:P + 1, 3:P - 1:1) g(o, a, b);
endmodule
