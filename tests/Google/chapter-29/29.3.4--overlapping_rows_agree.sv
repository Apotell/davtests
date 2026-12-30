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
:name: overlapping_rows_agree
:description: Rows that cover the same input combination with the same output are legal
:tags: 29.3.4 29.3.6
*/

// Checks in this file:
//   CHK1: two rows that cover 0 0 with the same output
//   CHK2: the same row written twice

primitive u_and (output y, input a, b);
  table
    // CHK1
    0 ? : 0 ;
    0 0 : 0 ;
    // CHK2
    1 1 : 1 ;
    1 1 : 1 ;
  endtable
endprimitive
