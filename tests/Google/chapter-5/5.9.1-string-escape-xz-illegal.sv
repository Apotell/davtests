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

// Escape sequences with x or z digits (IEEE 1800-2023 Sec 5.9.1, Table 5-1):
//   \ddd "It shall be illegal for an octal_digit in an escape sequence to be an
//          x_digit or a z_digit"
//   \xdd "It shall be illegal for a hex_digit in an escape sequence to be an
//          x_digit or a z_digit"
// Line 27 has an octal escape with an x digit, line 28 a hex escape with a z
// digit.

module top();
  initial begin
    $display("\1x");
    $display("\x1z");
  end
endmodule
