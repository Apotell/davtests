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
:name: nonansi_output_not_first_err
:description: A non-ANSI UDP header whose first port is an input is an error
:should_fail_because: the output port is not the first port in the port list
:tags: 29.3.1
*/

// Checks in this file:
//   CHK: the port declarations
//   ERR: the header lists the input a before the output y
//   OUT: the output declaration (the other place the error may be reported)

primitive p (a, y); // ERR
  // CHK
  output y; // OUT
  input a;
  table
    0 : 0 ;
  endtable
endprimitive
