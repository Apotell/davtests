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
:name: ansi_output_reg_redeclared_err
:description: A reg declaration after an ANSI UDP header that already declares output reg is a syntax error
:should_fail_because: an ANSI UDP header is followed by the state table
:tags: 29.3.1 29.3.2 A.5.1
*/

// Checks in this file:
//   ERR: a reg declaration follows the ANSI header

primitive p (output reg y, input a); reg y; table 0 : ? : 0 ; endtable endprimitive // ERR
