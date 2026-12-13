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

// Compilation-unit items (IEEE 1800-2023 Sec 3.12.1: visible within their own compilation unit), used
// from use_unit_items.sv.

class C #(parameter int W = 4);
  logic [W-1:0] v;
endclass

checker ck(logic a);
endchecker

property pr(a);
  a;
endproperty

sequence sq(a);
  a;
endsequence
