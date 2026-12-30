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
:name: input_decl_name_lists
:description: A non-ANSI UDP whose input declarations list one or more input port names
:tags: 29.3.2 A.5.2
*/

// Checks in this file:
//   CHK1: an input declaration with three names
//   CHK2: an input declaration with one name

primitive u_and4 (y, a, b, c, d);
  output y;
  // CHK1
  input a, b, c;
  // CHK2
  input d;
  table
    1 1 1 1 : 1 ;
    0 ? ? ? : 0 ;
    ? 0 ? ? : 0 ;
    ? ? 0 ? : 0 ;
    ? ? ? 0 : 0 ;
  endtable
endprimitive
