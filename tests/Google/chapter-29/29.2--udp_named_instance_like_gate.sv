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
:name: udp_named_instance_like_gate
:description: A named UDP instance is written and modeled like a named and-gate instance with the same terminals
:tags: 29.2 28.3 37.35 37.36
*/

// Checks in this file:
//   CHK1: a named and gate
//   CHK2: a named UDP instance with the same terminals

primitive udp_and (y, a, b);
  output y;
  input a, b;
  table
    0 ? : 0 ;
    ? 0 : 0 ;
    1 1 : 1 ;
  endtable
endprimitive

module top (input wire a, b, output wire y1, y2);
  // CHK1
  and g1 (y1, a, b);
  // CHK2
  udp_and u1 (y2, a, b);
endmodule
