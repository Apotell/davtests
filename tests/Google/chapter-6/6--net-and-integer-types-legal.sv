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

/*
:name: net_and_integer_types_legal
:description: legal declarations of nets, vectors and integer types, and the types they get
:tags: 6.3 6.3.2.1 6.6 6.6.1 6.6.3 6.6.4 6.6.5 6.6.6 6.7.1 6.9 6.9.1 6.10 6.11
*/

module top;
  logic l4;
  bit b2;
  trireg tr_def;
  trireg (small) signed [3:0] tr_small;
  trireg (large) #(0,0,50) tr_large;
  wire (strong0, weak1) ds = 1'b1;
  wire w;
  tri t;
  uwire uw;
  wand wa;
  triand ta;
  wor wo;
  trior tor;
  tri0 t0;
  tri1 t1;
  supply0 s0;
  supply1 s1;
  wire logic [3:0] wl;
  wire struct packed {logic ecc; logic [7:0] data;} memsig;
  wire logic wu [0:1];
  logic scalar;
  logic [-1:4] neg;
  logic [0:7] asc;
  logic signed [3:0] sv;
  bit [65535:0] wide;
  shortint si;
  int i;
  longint li;
  byte by;
  integer ig;
  time tm;
  int unsigned iu;
  reg rg;
endmodule

module nonansi(pa, pb);
  input [3:0] pa;
  output pb;
endmodule

`default_nettype tri1
module nonansi_tri1(px);
  input px;
endmodule
`default_nettype wire
