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

// IEEE 1800-2023 Sec 28.3.6: arrays of gate, switch and UDP instances. Sec 37.11 detail 1: the vpiExpr
// of an instance array is a vpiListOp operation over the array's connections as written in the source.

// Checks in this file:
//   CHK1: gate array
//   CHK2: switch array
//   CHK3: UDP array
//   CHK4: connections that are a part-select, a concatenation and a constant
//   CHK5: an implicit net as a terminal connection (Sec 6.10)

primitive udp_and(output y, input a, input b);
  table
    0 ? : 0;
    ? 0 : 0;
    1 1 : 1;
  endtable
endprimitive

module top;
  wire [3:0] g_out, g_a, g_b;
  wire [3:0] s_out, s_in;
  wire s_en;
  wire [3:0] u_out, u_a, u_b;
  wire [1:0] c_out;
  wire [3:0] i_out;
  // CHK1
  nand g_arr [3:0] (g_out, g_a, g_b);
  // CHK2
  nmos s_arr [3:0] (s_out, s_in, s_en);
  // CHK3
  udp_and u_arr [3:0] (u_out, u_a, u_b);
  // CHK4
  and c_arr [1:0] (c_out[1:0], {g_a[0], g_b[0]}, 1'b1);
  // CHK5
  buf i_arr [3:0] (i_out, imp);
endmodule
