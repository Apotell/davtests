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

// Decimal literals with x or z digits (IEEE 1800-2023 Sec 5.7.1, Syntax 5-2):
//   decimal_number ::= ... | [ size ] decimal_base x_digit { _ }
//                          | [ size ] decimal_base z_digit { _ }
// An x or z digit (or ?) is legal in a decimal literal only as its single
// digit. Lines 24 and 25 mix it with other digits.

module top();
  logic [15:0] a = 16'd1x;
  logic [15:0] b = 16'dx1;
endmodule
