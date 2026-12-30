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
:name: udp_unnamed_instance_like_gate
:description: The instance name is optional for a UDP instance, as for a gate instance
:tags: 29.2 28.3 29.8 37.35
*/

// Checks in this file:
//   CHK1: an unnamed and gate
//   CHK2: an unnamed UDP instance with the same terminals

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
  and (y1, a, b);
  // CHK2
  udp_and (y2, a, b);
endmodule
