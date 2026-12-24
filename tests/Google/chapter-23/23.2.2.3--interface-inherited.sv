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
:name: interface_inherited
:description: ports that omit everything after an interface or modport port
:tags: 23.2.2.3 25.5
*/

interface ifc;
  logic x;
  modport target (input x);
endinterface

module by_modport (ifc.target a, b, input logic c, d);
endmodule

module by_interface (ifc p, q, r[2]);
endmodule

module top;
  logic c, d;
  ifc i0(), i1();
  ifc arr[2]();
  by_modport u1(.a(i0), .b(i1), .c(c), .d(d));
  by_interface u2(.p(i0), .q(i1), .r(arr));
endmodule
