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
:name: star_covers_10_conflict_err
:description: * covers (10), so the rows * 0 and (10) 0 specify different next states
:should_fail_because: the same combination of inputs, including edges, shall not specify different output values
:tags: 29.3.4 29.3.6 29.6
*/

// Checks in this file:
//   CHK: the header and the first row
//   ERR: the row (10) 0 : ? : 1 ;
//   OTHER: the row it conflicts with (the other place the error may be reported)

// CHK
primitive p (output reg q, input clk, d);
  table
    * 0 : ? : 0 ; // OTHER
    (10) 0 : ? : 1 ; // ERR
  endtable
endprimitive
