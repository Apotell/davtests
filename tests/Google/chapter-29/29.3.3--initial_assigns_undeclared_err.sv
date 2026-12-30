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
:name: initial_assigns_undeclared_err
:description: A UDP initial statement that assigns an undeclared identifier is an error
:should_fail_because: the UDP initial statement assigns to the output port
:tags: 29.3.3 29.7
*/

// Checks in this file:
//   CHK: the port declarations and the row
//   ERR: the initial statement assigns st, which is not declared

// CHK
primitive p (output reg q, input d);
  initial st = 1'b1; // ERR
  table
    b : ? : - ;
  endtable
endprimitive
