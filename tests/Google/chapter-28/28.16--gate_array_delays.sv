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
:name: gate_array_delays
:description: arrays of gates declared with rise and fall delays and with min:typ:max delays
:tags: 28.16 28.3.5 28.16.1
*/

// Checks in this file:
//   CHK1: an array of nand gates with two delays
//   CHK2: an array of bufif1 gates with three min:typ:max delays

module top;
  wire [1:0] o1, o2, a, b;
  wire en;
  // CHK1
  nand #(2, 3) ga[1:0] (o1, a, b);
  // CHK2
  bufif1 #(1:2:3, 4:5:6, 7:8:9) gb[1:0] (o2, a, en);
endmodule
