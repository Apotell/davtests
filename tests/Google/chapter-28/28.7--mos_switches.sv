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
:name: mos_switches
:description: nmos, pmos, rnmos and rpmos switches
:tags: 28.7
*/

// Checks in this file:
//   CHK1: LRM pmos p1 (out, data, control)
//   CHK2: nmos, rnmos and rpmos with one, two and three delays

module top;
  wire out, data, control;
  // CHK1
  pmos p1 (out, data, control);
  // CHK2
  nmos #2 n1 (out, data, control);
  rnmos #(2, 3) rn1 (out, data, control);
  rpmos #(2, 3, 4) rp1 (out, data, control);
endmodule
