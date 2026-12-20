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
:name: mintypmax_procedural
:description: min:typ:max values in intra-assignment delays and in a delay control of a null statement
:tags: 28.16.1 9.4.1 10.4
*/

// Checks in this file:
//   CHK1: a blocking intra-assignment min:typ:max delay
//   CHK2: a nonblocking intra-assignment min:typ:max delay
//   CHK3: a min:typ:max delay control of a null statement

module top;
  logic a, b, c, d;
  initial begin
    // CHK1
    a = #(1:2:3) b;
    // CHK2
    c <= #(4:5:6) d;
    // CHK3
    #(7:8:9);
  end
endmodule
