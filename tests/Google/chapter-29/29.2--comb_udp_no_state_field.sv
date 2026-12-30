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
:name: comb_udp_no_state_field
:description: A UDP whose rows map inputs straight to the output, without a current-state field, is combinational
:tags: 29.2 29.4 37.36
*/

// Checks in this file:
//   CHK1: a combinational UDP
//   CHK2: an instance of it

// CHK1
primitive buf_udp (y, a);
  output y;
  input a;
  table
    // a : y
    0 : 0 ;
    1 : 1 ;
  endtable
endprimitive

module top (input wire a, output wire y1);
  // CHK2
  buf_udp u1 (y1, a);
endmodule
