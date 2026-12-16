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
:name: gate_array_range
:description: arrays of gate instances with ascending, descending and single-element ranges
:tags: 28.3.4 28.3.5
*/

// Checks in this file:
//   CHK1: LRM t_nand[0:7], one array of eight instances
//   CHK2: LRM x_nand[0:3] and y_nand[4:7] in one declaration
//   CHK3: LRM nand_array[1:4]
//   CHK4: descending range rev[3:0]
//   CHK5: equal bounds one[5:5] give a single instance
//   CHK6: an array of switches

module top;
  wire [7:0] o8, a8, b8;
  wire [3:0] o4a, o4b, o4c, o4d, a4, b4;
  wire o1, a1, io1, io2, en;
  // CHK1
  nand #2 t_nand[0:7](o8, a8, b8);
  // CHK2
  nand #2 x_nand[0:3](o4a, a4, b4), y_nand[4:7](o4b, a4, b4);
  // CHK3
  nand #2 nand_array[1:4](o4c, a4, b4);
  // CHK4
  buf rev[3:0](o4d, a4);
  // CHK5
  not one[5:5](o1, a1);
  // CHK6
  tranif1 sw[1:0](io1, io2, en);
endmodule
