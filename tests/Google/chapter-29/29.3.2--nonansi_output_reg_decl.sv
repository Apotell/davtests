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
:name: nonansi_output_reg_decl
:description: A non-ANSI sequential UDP that declares its output as output reg in one port declaration
:tags: 29.3.2 6.11.2 A.5.1 A.5.2
*/

// Checks in this file:
//   CHK: output reg q in a non-ANSI UDP

primitive u_latch (q, en, d);
  // CHK
  output reg q;
  input en, d;
  table
    1 0 : ? : 0 ;
    1 1 : ? : 1 ;
    0 ? : ? : - ;
  endtable
endprimitive
