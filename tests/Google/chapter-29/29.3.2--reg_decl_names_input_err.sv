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
:name: reg_decl_names_input_err
:description: A UDP reg declaration that names an input port is an error
:should_fail_because: the reg declaration of a UDP is for the output port
:tags: 29.3.2
*/

// Checks in this file:
//   CHK: the port declarations, the reg of the output and the rows
//   ERR: a reg declaration for the input d
//   DECL: the input declaration of d (the other place the error may be reported)

primitive p (q, clk, d);
  // CHK
  output q;
  reg q;
  reg d; // ERR
  input clk, d; // DECL
  table
    r 0 : ? : 0 ;
    r 1 : ? : 1 ;
  endtable
endprimitive
