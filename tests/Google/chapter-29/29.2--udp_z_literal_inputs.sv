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
:name: udp_z_literal_inputs
:description: The z literals 1'bz, 1'bZ and 'z connected to UDP inputs are legal
:tags: 29.2 29.3.5 29.8
*/

// Checks in this file:
//   CHK1: the literals 1'bz and 1'bZ on the inputs
//   CHK2: the literals 'z and 1'bx on the inputs

primitive udp_or (y, a, b);
  output y;
  input a, b;
  table
    1 ? : 1 ;
    ? 1 : 1 ;
    0 0 : 0 ;
  endtable
endprimitive

module top (input wire a, output wire y1, y2);
  // CHK1
  udp_or u1 (y1, 1'bz, 1'bZ);
  // CHK2
  udp_or u2 (y2, 'z, 1'bx);
endmodule
