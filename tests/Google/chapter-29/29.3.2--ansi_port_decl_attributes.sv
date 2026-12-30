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
:name: ansi_port_decl_attributes
:description: Attribute instances on the output and input declarations in an ANSI UDP header
:tags: 29.3.2 5.12 A.5.2
*/

// Checks in this file:
//   CHK: attribute instances on the output and on the input declaration of the ANSI header

// CHK
primitive u_xor ((* keep *) output y, (* pin = 2 *) input a, b);
  table
    0 0 : 0 ;
    0 1 : 1 ;
    1 0 : 1 ;
    1 1 : 0 ;
  endtable
endprimitive
