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
:name: conflicting_level_rows_err
:description: Two combinational UDP rows with the same inputs and different outputs are an error
:should_fail_because: the same combination of inputs shall not specify different output values
:tags: 29.3.4
*/

// Checks in this file:
//   CHK: the header and the legal rows
//   ERR: the row 0 1 : 1 ;
//   OTHER: the row it conflicts with (the other place the error may be reported)

// CHK
primitive p (output y, input a, b);
  table
    0 1 : 0 ; // OTHER
    0 1 : 1 ; // ERR
  endtable
endprimitive
