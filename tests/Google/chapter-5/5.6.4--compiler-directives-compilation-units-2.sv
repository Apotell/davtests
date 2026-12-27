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

// The second file (see 5.6.4--compiler-directives-compilation-units-1.sv). As a
// separate unit, the `else branch is taken (unit2_no_macro) and unit2_nettype's
// net type is wire; in one unit with the first file, `ifdef and none apply.

`ifdef UNIT1_MACRO
module unit2_macro();
endmodule
`else
module unit2_no_macro();
endmodule
`endif

module unit2_nettype();
endmodule
