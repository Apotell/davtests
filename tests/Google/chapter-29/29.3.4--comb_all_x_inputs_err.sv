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
:name: comb_all_x_inputs_err
:description: A combinational UDP row whose inputs are all x and whose output is not x is an error
:should_fail_because: if all input values are x, the output state shall be x
:tags: 29.3.4 29.4
*/

// Checks in this file:
//   CHK: the header and the legal rows
//   ERR: the row x x : 1 ;

// CHK
primitive p (output y, input a, b);
  table
    0 0 : 0 ;
    x x : 1 ; // ERR
  endtable
endprimitive
