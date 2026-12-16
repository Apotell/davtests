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
:name: net_type_strengths
:description: tri0, tri1, supply0, supply1 and trireg nets with their charge strengths
:tags: 28.15 28.15.1 28.15.2 28.15.3
*/

// Checks in this file:
//   CHK1: tri0 and tri1 nets
//   CHK2: supply0 and supply1 nets
//   CHK3: trireg nets with each charge strength and the default

module top;
  // CHK1
  tri0 pd;
  tri1 pu;
  // CHK2
  supply0 gnd;
  supply1 vcc;
  // CHK3
  trireg tdflt;
  trireg (large) tl;
  trireg (medium) tm;
  trireg (small) ts;
endmodule
