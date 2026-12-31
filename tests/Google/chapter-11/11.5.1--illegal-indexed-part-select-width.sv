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

// Indexed part-selects whose width is not a positive constant (IEEE 1800-2023 Sec 11.5.1).

module top;
  logic [7:0] a, b;
  int i;
  initial begin
    b[3:0] = a[i+:0];
    b[3:0] = a[i-:-2];
    b[3:0] = a[i+:4'd0];
    b[3:0] = a[i+:1'bx];
    b[3:0] = a[i+:4];
    b[2:0] = a[2-:3];
  end
endmodule

// Widths and bounds that have to be evaluated, and operands that have no bits to select.
module bounds;
  localparam ZERO = 0;
  localparam MINUS_ONE = -1;
  parameter real PR = 1.5;
  logic [7:0] a, b;
  logic [0:7] up;
  logic s;
  real r;
  int n;
  initial begin
    b[3:0] = a[n+:ZERO];
    b[3:0] = a[n-:MINUS_ONE];
    b[3:0] = a[n+:(1-1)];
    b[3:0] = a[n+:n];
    b[3:0] = a[n+:1.5];
    b[3:0] = a[n:0];
    b[3:0] = a[3:n];
    b[3:0] = a[0:3];
    b[3:0] = up[3:0];
    b[0] = s[0];
    b[0] = s[0:0];
    b[0] = r[0];
    b[0] = PR[0];
    b[3:0] = a[3:0];
    b[3:0] = up[0:3];
  end
endmodule

// Expressions that are not constant (IEEE 1800-2023 Sec 11.2.1).
module constant_expressions;
  function void nothing();
  endfunction
  int v;
  string s;
  localparam int Q[$] = '{1, 2};
  localparam P0 = v + 1;
  localparam P1 = $clog2(v);
  localparam P2 = s.len();
  localparam P3 = v;
  localparam P4 = $random;
  localparam P5 = nothing();
  logic [v:0] x;
  localparam P6 = Q.pop_front();
endmodule
