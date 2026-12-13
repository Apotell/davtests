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

// Instances of the definitions declared in definitions.sv. The UDP instances use the forms only a UDP
// instantiation allows (Sec 29.8, A.4.1.1 udp_instantiation): no instance name, a drive strength, a
// delay.

module top(input logic a, input logic b);
  wire y0, y1, y2, y3;
  udp_and (y0, a, b);
  udp_and g1 (y1, a, b);
  udp_and (strong0, strong1) g2 (y2, a, b);
  udp_and #1 g3 (y3, a, b);
  sub u_sub (.a(a));
  ifc u_ifc ();
  prg u_prg (.a(a));
endmodule
