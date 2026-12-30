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
:name: udp_attribute_instance
:description: Attribute instances before the primitive keyword attach to the UDP definition
:tags: 29.3 5.12
*/

// Checks in this file:
//   CHK1: two attribute instances, cell_kind and keep
//   CHK2: the UDP they precede

// CHK1
(* cell_kind = "inv" *)
(* keep *)
// CHK2
primitive u_attr (y, a);
  output y;
  input a;
  table
    0 : 1 ;
    1 : 0 ;
  endtable
endprimitive
