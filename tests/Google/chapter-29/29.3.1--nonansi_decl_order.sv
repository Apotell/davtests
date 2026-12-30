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
:name: nonansi_decl_order
:description: In a non-ANSI UDP the port declarations may come in any order; the header port list fixes the port order
:tags: 29.3.1 29.3.4 29.8
*/

// Checks in this file:
//   CHK1: the header port list is (y, b, a)
//   CHK2: the inputs are declared first, in the order a, b; the output last
//   CHK3: an instance

// CHK1
primitive u_sel (y, b, a);
  // CHK2
  input a, b;
  output y;
  table
    // b a : y
    0 1 : 1 ;
    1 ? : 0 ;
    0 0 : 0 ;
  endtable
endprimitive

module top (input wire i0, i1, output wire o);
  // CHK3
  u_sel u1 (o, i0, i1);
endmodule
