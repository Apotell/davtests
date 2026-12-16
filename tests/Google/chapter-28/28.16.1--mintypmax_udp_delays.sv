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
:name: mintypmax_udp_delays
:description: instances of a user-defined primitive with min:typ:max delays
:tags: 28.16.1 29.8
*/

// Checks in this file:
//   CHK1: a UDP instance with min:typ:max rise and fall delays
//   CHK2: a UDP instance with one min:typ:max delay

primitive u_and (out, a, b);
  output out;
  input a, b;
  table
    0 ? : 0;
    ? 0 : 0;
    1 1 : 1;
  endtable
endprimitive

module top;
  wire o1, o2, a, b;
  // CHK1
  u_and #(1:2:3, 4:5:6) u1(o1, a, b);
  // CHK2
  u_and #(2:3:4) u2(o2, a, b);
endmodule
