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
:name: tri_pull_ports
:description: tri0 and tri1 ports, one of them left unconnected by the parent
:tags: 28.15.1 6.6.5 23.2.2
*/

// Checks in this file:
//   CHK1: ANSI tri1 and tri0 ports
//   CHK2: a non-ANSI input declared tri1
//   CHK3: a parent leaving the tri1 port unconnected

module drv (input tri1 en, input tri0 rst, output tri0 [3:0] q);
  // CHK1
  assign q = en ? 4'b0101 : 4'b0000;
endmodule

module old_cell (a, y);
  input a;
  output y;
  // CHK2
  tri1 a;
  buf b(y, a);
endmodule

module top;
  wire r, y;
  wire [3:0] q;
  // CHK3
  drv c(.en(), .rst(r), .q(q));
  old_cell o(.a(), .y(y));
endmodule
