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
:name: ansi_inout_port_err
:description: An inout port declaration in an ANSI UDP header is a syntax error
:should_fail_because: inout ports are not permitted on UDPs
:tags: 29.3.1 A.5.1
*/

// Checks in this file:
//   ERR: an inout port declaration in the ANSI port list

primitive p (output y, inout a); table 0 : 0 ; endtable endprimitive // ERR
