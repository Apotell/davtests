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
:name: net_drive_strength
:description: drive strengths on net declaration assignments and continuous assignments
:tags: 28.11 10.3.4
*/

// Checks in this file:
//   CHK1: net declaration assignments with a drive strength
//   CHK2: highz1 in a net declaration drive strength
//   CHK3: continuous assignments with a drive strength, one with highz0
//   CHK4: no drive strength: (strong1, strong0)

module top;
  wire a, b;
  // CHK1
  wire (weak1, strong0) w1 = a;
  wire (pull0, supply1) w2 = b;
  // CHK2
  wire (highz1, strong0) w3 = a;
  wire w4, w5, w6;
  // CHK3
  assign (strong1, weak0) w4 = a;
  assign (pull1, highz0) w5 = b;
  // CHK4
  assign w6 = a;
endmodule
