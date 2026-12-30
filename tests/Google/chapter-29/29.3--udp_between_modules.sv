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
:name: udp_between_modules
:description: A UDP defined between two modules is instantiated in both, before and after its definition
:tags: 29.3 29.8
*/

// Checks in this file:
//   CHK1: an instance before the definition
//   CHK2: the definition, between the two modules
//   CHK3: an instance after the definition

module m1 (input wire a, output wire y1);
  // CHK1
  u_inv i1 (y1, a);
endmodule // M1END

// CHK2
primitive u_inv (y, a);
  output y;
  input a;
  table
    0 : 1 ;
    1 : 0 ;
  endtable
endprimitive

module m2 (input wire a, output wire y2);
  // CHK3
  u_inv i2 (y2, a);
endmodule
