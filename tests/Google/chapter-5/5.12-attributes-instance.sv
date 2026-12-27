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

// Attributes on a module item and on a port connection (IEEE 1800-2023 Sec
// 5.12): "An attribute_instance can appear in the SystemVerilog description as
// a prefix attached to a declaration, a module item, a statement, or a port
// connection."
// Line 28: keep is on the instance u, conn_attr on its connection to a.

module sub(input logic a);
endmodule

module top();
  wire w;
  (* keep *) sub u ( (* conn_attr *) .a(w) );
endmodule
