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

// 23.2.2.1: "Each port_identifier in a port_expression in the list of ports for the module
// declaration shall also be declared in the body of the module as one of the following port
// declarations: input, output, inout (bidirectional), ref, or as an interface port". The rule
// covers every port_reference of a port_expression: the prefix of a select, each part of a
// concatenation, and the expression of an explicitly named port.
module sel(b[1:0]);        // ERR: b
endmodule

module cat({a, c});        // ERR: c
  input a;
endmodule

module expl(.p({d, f}));   // ERR: f
  input d;
endmodule

// N is not a port_identifier but a name used in the select (23.9): undeclared, it is an
// undefined name, while a is declared.
module idx(a[N-1:0]);      // ERR: N
  input [3:0] a;
endmodule
