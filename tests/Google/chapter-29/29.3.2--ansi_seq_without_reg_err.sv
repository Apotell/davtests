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
:name: ansi_seq_without_reg_err
:description: An ANSI UDP with a sequential table whose output is not declared output reg is an error
:should_fail_because: a sequential UDP shall contain a reg declaration for the output port
:tags: 29.3.2 29.6
*/

// Checks in this file:
//   CHK: the port declarations and the sequential rows
//   ERR: the output declaration of the ANSI header has no reg
//   ROW: the first row with a current-state field (the other place the error may be reported)

// CHK
primitive p (output q, input clk, d); // ERR
  table
    r 0 : ? : 0 ; // ROW
    r 1 : ? : 1 ;
  endtable
endprimitive
