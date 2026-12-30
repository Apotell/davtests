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
:name: nonansi_output_declared_last
:description: A non-ANSI UDP whose output is first in the header but declared after the inputs
:tags: 29.3.1 29.3.2
*/

// Checks in this file:
//   CHK1: the output y is first in the header
//   CHK2: the output is declared after the inputs

// CHK1
primitive u_nand (y, a, b);
  // CHK2
  input a, b;
  output y;
  table
    1 1 : 0 ;
    0 ? : 1 ;
    ? 0 : 1 ;
  endtable
endprimitive
