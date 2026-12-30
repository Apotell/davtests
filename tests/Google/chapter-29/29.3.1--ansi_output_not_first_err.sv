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
:name: ansi_output_not_first_err
:description: An ANSI UDP header whose first port declaration is an input is a syntax error
:should_fail_because: the output port is not the first port in the port list
:tags: 29.3.1 A.5.1
*/

// Checks in this file:
//   ERR: the ANSI port list starts with an input declaration

primitive p (input a, output y); table 0 : 0 ; endtable endprimitive // ERR
