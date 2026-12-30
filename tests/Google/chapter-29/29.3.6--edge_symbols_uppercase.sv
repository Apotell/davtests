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
:name: edge_symbols_uppercase
:description: The uppercase edge symbols R, F, P and N in sequential UDP rows
:tags: 29.3.6 29.6 A.5.3
*/

// Checks in this file:
//   R: R rows
//   F: an F row
//   P: P rows
//   N: an N row

primitive u_rf (output reg q, input clk, d);
  table
    R 0 : ? : 0 ; // R
    R 1 : ? : 1 ; // R
    F ? : ? : - ; // F
    ? * : ? : - ;
  endtable
endprimitive // END_U_RF

primitive u_pn (output reg q, input clk, d);
  table
    P 0 : 0 : 0 ; // P
    P 1 : 1 : 1 ; // P
    N ? : ? : - ; // N
    ? * : ? : - ;
  endtable
endprimitive // END_U_PN
