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
:name: system_calls_legal
:description: legal forms of the Clause 20 system tasks and functions
:tags: 20.4.2 20.5 20.6.2 20.6.3 20.7 20.8 20.9 20.10.1 20.11 20.15 20.16 20.17
*/

module other;
endmodule

module top;
  typedef logic [7:0] byte_t;
  int fa [4];
  int ia [int];
  parameter int P = $;
  parameter int Q = 5;

  // Calls in constant expressions (20.5, 20.6.2, 20.6.3, 20.7, 20.8, 20.9)
  localparam int c_rtoi = $rtoi(2.5);
  localparam real c_itor = $itor(3);
  localparam int c_signed = $signed(4'b1111);
  localparam real c_sqrt = $sqrt(4.0);
  localparam int c_clog2 = $clog2(17);
  localparam int c_ones = $countones(4'b1011);
  localparam int c_size = $size(fa);
  localparam bit c_unb = $isunbounded(P);
  localparam bit c_bnd = $isunbounded(Q);
  logic [$bits(byte_t)-1:0] w;

  // Elaboration severity tasks outside procedural code (20.10.1)
  $info("module level %0d", c_size);
  if (1) begin : g
    $warning("in a generate block");
  end

  real x, y;
  int r;
  bit [3:0] v;
  logic [0:3] mem [0:3];
  logic [0:3] in_t, out_t;

  initial begin
    $printtimescale(other);  // 20.4.2
    $printtimescale($unit);
    // 20.8.2, Table 20-4
    y = $sin(x); y = $cos(x); y = $tan(x); y = $asin(x); y = $acos(x); y = $atan(x);
    y = $sinh(x); y = $cosh(x); y = $tanh(x); y = $asinh(x); y = $acosh(x); y = $atanh(x);
    r = $countbits(v, 1'b1, 1'bx);  // 20.9
    r = $left(ia);  // 20.7, integral index type
    // 20.11
    $asserton; $assertoff(0, top); $assertkill(1, top.g);
    $assertpasson; $assertpassoff; $assertfailon; $assertfailoff;
    $assertnonvacuouson; $assertvacuousoff;
    $assertcontrol(3, 1, 7, 0, top);
    // 20.15
    $q_initialize(1, 1, 10, r);
    $q_add(1, 2, 3, r);
    $q_remove(1, r, r, r);
    r = $q_full(1, r);
    $q_exam(1, 1, r, r);
    // 20.16
    $async$and$array(mem, in_t, out_t);
    $sync$nor$plane(mem, in_t, out_t);
    // 20.17
    $system("ls");
    r = $system("ls");
    $stacktrace;
    r = $stacktrace;
  end
endmodule
