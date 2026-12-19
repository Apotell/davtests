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

// IEEE 1800-2023 Sec 23.10.2: in an ordered parameter value assignment the values are assigned in the
// order the parameters are declared, and local parameters "are not considered part of the ordered list
// for parameter value assignment, even if the local parameter appears in a module's
// parameter_port_list". An ordered override past the last overridable parameter is in error.

// Only A is overridable: no parameter keyword follows the localparam, so B, C and D are all local
// (Sec 6.20.4).
module sub #(int A, localparam B = 1, C = 2, int D = 3);
endmodule

// No parameter at all.
module noparam;
endmodule

class C #(type T = int);
endclass

module top;
  sub #(10, 20) s1();        // 20: no parameter to go to
  sub #(10) s2();            // legal
  noparam #(5) n1();         // 5: no parameter to go to
  C #(int, byte) c;          // byte: no parameter to go to
  sub #(10, 20) s3();        // the same 20 again: in error here too
endmodule
