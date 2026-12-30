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
:name: seq_udp_edge_flip_flop
:description: An edge-sensitive flip-flop is a sequential UDP: rows with edges and a current-state field
:tags: 29.2 29.6 37.36
*/

// Checks in this file:
//   CHK1: an edge-sensitive sequential UDP
//   CHK2: an instance of it

// CHK1
primitive dff_udp (q, clk, d);
  output q;
  reg q;
  input clk, d;
  table
    // clk d : q : q+
    r 0 : ? : 0 ;
    r 1 : ? : 1 ;
    f ? : ? : - ;
    ? * : ? : - ;
  endtable
endprimitive

module top (input wire clk, d, output wire q1);
  // CHK2
  dff_udp u1 (q1, clk, d);
endmodule
