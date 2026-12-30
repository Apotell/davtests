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
:name: nonansi_undeclared_port_err
:description: A non-ANSI UDP header port without a port declaration is an error
:should_fail_because: a port of the header has no port declaration
:tags: 29.3.1 29.3.2 23.2.2.1
*/

// Checks in this file:
//   CHK: the declared ports y and a, and the row
//   ERR: the header port b is never declared
//   DECL: the last port declaration (the other place the error may be reported)

primitive p (y, a, b); // ERR
  // CHK
  output y;
  input a; // DECL
  table
    0 0 : 0 ;
  endtable
endprimitive
