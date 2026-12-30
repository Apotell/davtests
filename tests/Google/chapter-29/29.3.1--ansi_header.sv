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
:name: ansi_header
:description: An ANSI UDP header declaring the output and a list of inputs, followed directly by the state table
:tags: 29.3.1 29.3.2 37.36
*/

// Checks in this file:
//   CHK1: an ANSI header with one input declaration listing a, b and c
//   CHK2: an instance

// CHK1
primitive u_or3 (output y, input a, b, c);
  table
    1 ? ? : 1 ;
    ? 1 ? : 1 ;
    ? ? 1 : 1 ;
    0 0 0 : 0 ;
  endtable
endprimitive

module top (input wire i0, i1, i2, output wire o);
  // CHK2
  u_or3 u1 (o, i0, i1, i2);
endmodule
