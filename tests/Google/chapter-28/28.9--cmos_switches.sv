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
:name: cmos_switches
:description: cmos and rcmos switches and the nmos/pmos pair equivalent to cmos
:tags: 28.9
*/

// Checks in this file:
//   CHK1: LRM cmos (w, datain, ncontrol, pcontrol), unnamed
//   CHK2: LRM equivalent nmos/pmos pair, unnamed
//   CHK3: rcmos with three delays, cmos with one

module top;
  wire w, v, datain, ncontrol, pcontrol;
  // CHK1
  cmos (w, datain, ncontrol, pcontrol);
  // CHK2
  nmos (w, datain, ncontrol);
  pmos (w, datain, pcontrol);
  // CHK3
  rcmos #(1, 2, 3) rc (v, datain, ncontrol, pcontrol);
  cmos #4 c1 (v, datain, ncontrol, pcontrol);
endmodule
