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
:name: edge_symbols_lowercase
:description: The edge symbols r, f, p, n and * in sequential UDP rows
:tags: 29.3.6 29.6 A.5.3
*/

// Checks in this file:
//   R: r rows
//   F: an f row
//   STAR: a * row
//   P: p rows
//   N: an n row

primitive u_rf (output reg q, input clk, d);
  table
    r 0 : ? : 0 ; // R
    r 1 : ? : 1 ; // R
    f ? : ? : - ; // F
    ? * : ? : - ; // STAR
  endtable
endprimitive // END_U_RF

primitive u_pn (output reg q, input clk, d);
  table
    p 0 : 0 : 0 ; // P
    p 1 : 1 : 1 ; // P
    n ? : ? : - ; // N
    ? * : ? : - ; // STAR
  endtable
endprimitive // END_U_PN
