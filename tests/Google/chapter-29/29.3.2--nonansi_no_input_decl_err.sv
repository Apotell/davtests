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
:name: nonansi_no_input_decl_err
:description: A non-ANSI UDP with an output declaration but no input declaration is an error
:should_fail_because: a UDP shall contain input port declarations
:tags: 29.3.2
*/

// Checks in this file:
//   CHK: the output declaration and the row
//   ERR: the UDP has no input declaration
//   DECL: the only port declaration (the other place the error may be reported)

primitive p (y, a); // ERR
  // CHK
  output y; // DECL
  table
    0 : 0 ;
  endtable
endprimitive
