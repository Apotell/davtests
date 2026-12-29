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

/*
:name: lexical_rules_illegal
:description: forms that break a lexical rule of Clause 5
:should_fail_because: each marked line breaks a "shall not" or "illegal" rule of Clause 5
:tags: 5.6.3 5.7.1 5.8 5.9.1 5.12
*/

module top;
  logic [7:0] d1 = 8'd1x;              // 5.7.1: x in a decimal literal with two digits
  logic [7:0] d2 = 8'd?1;              // 5.7.1: ? in a decimal literal with two digits
  realtime t1 = 1 ns;                  // 5.8: space between the number and the time unit
  realtime t2 = 2.5 ps;                // 5.8: space between the number and the time unit
  string s1 = "\1x2";                  // 5.9.1: x digit in an octal escape
  string s2 = "\xz1";                  // 5.9.1: z digit in a hexadecimal escape
  (* foo = 1 + (* bar *) 2 *) logic z; // 5.12: attribute instance inside an attribute value
  initial $ display("x");              // 5.6.3: white space after $
endmodule
