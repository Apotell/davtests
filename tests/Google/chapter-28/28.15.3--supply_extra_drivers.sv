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
:name: supply_extra_drivers
:description: supply0 and supply1 nets with net declaration assignments and gates as extra drivers
:tags: 28.15.3 6.6.6 10.3.4 28.12.1
*/

// Checks in this file:
//   CHK1: net declaration assignments on supply nets
//   CHK2: a pull-strength gate driving a supply net

module top;
  wire a;
  // CHK1
  supply1 vdd = 1'b0;
  supply0 gnd = 1'b1;
  // CHK2
  supply0 g2;
  buf (pull0, pull1) b(g2, a);
endmodule
