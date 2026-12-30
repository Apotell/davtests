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
:name: udp_second_output_err
:description: A UDP that declares a second output port is illegal
:should_fail_because: a UDP has exactly one output
:tags: 29.2 29.3.1 29.3.2
*/

// Checks in this file:
//   CHK: the first output, the input and the rows
//   ERR: a second output port declaration
//   HDR: the header that lists y2 (the other place the error may be reported)

primitive two_out (y, y2, a); // HDR
  // CHK
  output y;
  output y2; // ERR
  input a;
  table
    0 : 0 ;
    1 : 1 ;
  endtable
endprimitive
