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
:name: initial_lowercase_base_values
:description: Sequential UDP initial statements assigning 1'b0, 1'b1, 1'bx and 1'bX
:tags: 29.3.3 29.7 A.5.3
*/

// Checks in this file:
//   B0: initial value 1'b0
//   B1: initial value 1'b1
//   B2: initial value 1'bx
//   B3: initial value 1'bX

primitive u_b0 (output reg q, input d); initial q = 1'b0; table b : ? : - ; endtable endprimitive // B0
primitive u_b1 (output reg q, input d); initial q = 1'b1; table b : ? : - ; endtable endprimitive // B1
primitive u_bx (output reg q, input d); initial q = 1'bx; table b : ? : - ; endtable endprimitive // B2
primitive u_bxu (output reg q, input d); initial q = 1'bX; table b : ? : - ; endtable endprimitive // B3
