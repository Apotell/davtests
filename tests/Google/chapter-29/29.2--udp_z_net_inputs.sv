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
:name: udp_z_net_inputs
:description: Nets carrying z (an undriven tri net and a net assigned 1'bz) connected to UDP inputs are legal
:tags: 29.2 29.3.5 29.8 6.6.1 6.7.1
*/

// Checks in this file:
//   CHK1: an undriven tri net and a wire assigned 1'bz on the inputs

primitive udp_or (y, a, b);
  output y;
  input a, b;
  table
    1 ? : 1 ;
    ? 1 : 1 ;
    0 0 : 0 ;
  endtable
endprimitive

module top (output wire y1);
  tri t;
  wire w = 1'bz;
  // CHK1
  udp_or u1 (y1, t, w);
endmodule
