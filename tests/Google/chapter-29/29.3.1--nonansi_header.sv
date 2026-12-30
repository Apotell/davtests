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
:name: nonansi_header
:description: A non-ANSI UDP header (port names only) followed by one port declaration per port and the state table
:tags: 29.3.1 29.3.2 29.8 37.36
*/

// Checks in this file:
//   CHK1: the header lists the port names y, a and b
//   CHK2: one declaration per port
//   CHK3: an instance

// CHK1
primitive u_and (y, a, b);
  // CHK2
  output y;
  input a;
  input b;
  table
    1 1 : 1 ;
    0 ? : 0 ;
    ? 0 : 0 ;
  endtable
endprimitive

module top (input wire i0, i1, output wire o);
  // CHK3
  u_and u1 (o, i0, i1);
endmodule
