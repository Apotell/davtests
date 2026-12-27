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

// Nested attribute instances (IEEE 1800-2023 Sec 5.12): "Nesting of attribute
// instances is disallowed. It shall be illegal to specify the value of an
// attribute with a constant expression that contains an attribute instance."
// Line 23 gives attribute a a value that contains the attribute instance b.

module top();
  (* a = (* b *) 1 *) logic w;
endmodule
