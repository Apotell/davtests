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

// Compiler directives and compilation units (IEEE 1800-2023 Sec 5.6.4): "The
// directive shall remain in effect for the rest of the compilation unit (see
// 3.12.1) unless a different compiler directive specifies otherwise." and "A
// compiler directive shall not affect other compilation units."
// With 5.6.4--compiler-directives-compilation-units-2.sv as a separate
// compilation unit (-fileunit), the macro and the default net type set here
// do not reach the second file; compiled as one unit, they do.

`define UNIT1_MACRO
`default_nettype none

module unit1();
endmodule
