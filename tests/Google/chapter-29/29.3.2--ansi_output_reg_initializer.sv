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
:name: ansi_output_reg_initializer
:description: An ANSI output reg declaration with an initial value
:tags: 29.3.2 29.3.3 29.7 A.5.2
*/

// Checks in this file:
//   CHK: output reg q = 1'b1 in the ANSI header

// CHK
primitive u_srff (output reg q = 1'b1, input s, r);
  table
    1 0 : ? : 1 ;
    0 1 : ? : 0 ;
    0 0 : ? : - ;
  endtable
endprimitive
