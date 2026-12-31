// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: equality_op
:description: equality operator test
:type: simulation parsing
:tags: 11.4.5 11.2.2 11.3.2 11.3.3 11.4.3 11.4.3.1 11.4.4 11.4.6 11.4.7 11.4.8 11.4.10 11.4.11 11.4.13 11.5.1 11.5.2 11.8.4 11.10.2 11.10.3
*/
module top();

reg [7:0] a, b, c, d, e, f;

initial begin
    a = 8'b1101x001;
    b = 8'b1101x000;
    c = 8'b1101z001;
    d = 8'b1101z000;
    e = 8'b11011001;
    f = 8'b11011000;

    $display(":assert: (0 == %d)", a == b);
    $display(":assert: (0 == %d)", c == d);
    $display(":assert: (0 == %d)", e == f);

    $display(":assert: (0 == %d)", a === b);
    $display(":assert: (0 == %d)", c === d);
    $display(":assert: (0 == %d)", e === f);
end

endmodule

// Operators grouped by precedence and associativity alone (IEEE 1800-2023 Table 11-2).
module precedence;
  int a, b, c, d, e;
  initial begin
    // one row of the table against the next
    a = -b ** c;
    a = b * c ** d;
    a = b + c * d;
    a = b << c + d;
    a = b < c << d;
    a = b == c < d;
    a = b & c == d;
    a = b ^ c & d;
    a = b | c ^ d;
    a = b && c | d;
    a = b || c && d;
    a = b || c ? d : e;
    a = b -> c ? d : e;
    // operators of the same row
    a = b ** c ** d;
    a = b / c * d;
    a = b + c - d;
    a = b << c >>> d;
    a = b < c >= d;
    a = b == c !== d;
    a = b ^ c ~^ d;
    a = b ? c : d ? e : a;
    a = b -> c -> d;
    a = b <-> c <-> d;
    a = b -> c <-> d;
    // parentheses
    a = (b + c) * d;
  end
endmodule

// Operators on constant operands, so the standard fixes each value without simulation.
module constants;
  localparam logic [7:0] V = 8'h5a;
  localparam int A[3] = '{10, 20, 30};
  localparam logic [79:0] H = "Hello";

  // IEEE 1800-2023 Sec 11.3.3
  localparam DIV_SIGNED = -12 / 3;
  localparam DIV_UNSIGNED = -'d12 / 3;
  localparam DIV_SIGNED_BASE = -'sd12 / 3;
  localparam DIV_SIZED = -4'sd12 / 3;

  // IEEE 1800-2023 Sec 11.4.3
  localparam DIV_POS = 7 / 2;
  localparam DIV_NEG = -7 / 2;
  localparam MOD_NEG_LEFT = -10 % 3;
  localparam MOD_NEG_RIGHT = 11 % -3;
  localparam ADD_X = 4'b1x01 + 4'd1;
  localparam MUL_Z = 1'bz * 0;
  localparam DIV_ZERO = 7 / 0;
  localparam MOD_ZERO = 7 % 0;
  localparam POW_INT = 2 ** 3;
  localparam POW_REAL_LEFT = 2.0 ** 3;
  localparam POW_REAL_RIGHT = 9 ** 0.5;
  localparam POW_SELF = 9.0 ** (1 / 2);
  localparam POW_ZERO_NEG = 0 ** -1;
  localparam POW_MINUS_ONE = (-1) ** -3;

  // IEEE 1800-2023 Sec 11.4.3.1
  localparam TO_SIGNED = $signed(8'hff);
  localparam TO_UNSIGNED = $unsigned(-4);
  localparam SIGNED_HEX = 8'shff + 0;

  // IEEE 1800-2023 Sec 11.4.4
  localparam LT_TRUE = 2 < 3;
  localparam LE_FALSE = 4 <= 3;
  localparam LT_X = 4'bx001 < 4'd3;
  localparam GT_Z = 4'd3 > 4'bz001;
  localparam LT_UNSIGNED = -1 < 4'd1;
  localparam LT_SIGNED = -1 < 4'sd1;
  localparam LT_REAL = 1.5 < 2;
  localparam LT_EXTENDED = 4'sb1111 < 8'sb00000000;

  // IEEE 1800-2023 Sec 11.4.5
  localparam EQ_X = 4'b1x01 == 4'b1x01;
  localparam NE_X = 4'b1x01 != 4'b1x01;
  localparam EQ_DIFFERENT = 4'b1x01 == 4'b0001;
  localparam NE_DIFFERENT = 4'b1z01 != 4'b0001;
  localparam CASE_EQ_SAME = 4'b1x01 === 4'b1x01;
  localparam CASE_EQ_X_Z = 4'b1x01 === 4'b1z01;
  localparam CASE_NE_SAME = 4'b1z01 !== 4'b1z01;
  localparam CASE_NE_X_Z = 4'b1x01 !== 4'b1z01;

  // IEEE 1800-2023 Sec 11.4.6
  localparam WILD_MATCH = 4'b1101 ==? 4'b1x01;
  localparam WILD_DIFFERENT = 4'b0101 ==? 4'b1x01;
  localparam WILD_LEFT_X = 4'b1x01 ==? 4'b1101;

  // IEEE 1800-2023 Sec 11.4.7
  localparam AND_FALSE = 237 && 0;
  localparam OR_TRUE = 237 || 0;
  localparam NOT_TRUE = !5;
  localparam AND_X_FALSE = 1'bx && 1'b0;
  localparam AND_X_TRUE = 1'bx && 1'b1;
  localparam OR_X_TRUE = 1'bx || 1'b1;
  localparam OR_X_FALSE = 1'bx || 1'b0;
  localparam NOT_X = !1'bx;
  localparam IMPLY_TRUE = 0 -> 0;
  localparam IMPLY_FALSE = 1 -> 0;
  localparam EQUIV_TRUE = 1 <-> 2;
  localparam EQUIV_X = 1'bx <-> 1'b1;
  localparam IMPLY_X_TRUE = 1'bx -> 1'b1;

  // IEEE 1800-2023 Sec 11.4.8
  localparam AND_BITS = 4'b11xz & 4'b0101;
  localparam NOT_BITS = ~4'b10xz;
  localparam OR_ZERO_EXTENDED = 8'hf0 | 4'hf;
  localparam OR_SIGN_EXTENDED = 8'sh00 | 4'sb1000;

  // IEEE 1800-2023 Sec 11.4.10
  localparam SHR_LOGICAL = 8'b10001000 >> 3;
  localparam SHR_UNSIGNED = 8'h88 >>> 3;
  localparam SHR_SIGNED = -8 >>> 2;
  localparam SHR_X = 4'b1000 >> 1'bx;
  localparam SHR_SIGNED_BITS = 4'sb1000 >>> 2;

  // IEEE 1800-2023 Sec 11.4.11
  localparam COND_X = 1'bx ? 4'b0101 : 4'b0110;
  localparam COND_X_SAME = 1'bx ? 4'd5 : 4'd5;

  // IEEE 1800-2023 Sec 11.5.1, 11.5.2
  localparam SELECT_OUT = V[8];
  localparam SELECT_PARTLY_OUT = V[11:4];
  localparam ELEMENT_OUT = A[9];

  // IEEE 1800-2023 Sec 11.8.4
  localparam EXTEND_X = 8'(4'sbx001);
  localparam EXTEND_Z = 8'(4'sbz001);

  // IEEE 1800-2023 Sec 11.10.2, 11.10.3
  localparam PADDED = H == "Hello";
  localparam EMPTY_IS_NUL = "" == "\0";
  localparam EMPTY_IS_NOT_ZERO = "" == "0";
endmodule

// Sets with ranges (IEEE 1800-2023 Sec 11.4.13).
module sets;
  int a;
  logic in;
  initial begin
    in = a inside {[16:23], 40, [47:$]};
    in = 3'bz11 inside {3'b1?1, 3'b011};
  end
endmodule

// Whole arrays, slices and structures copied, passed and compared (IEEE 1800-2023 Sec 11.2.2).
module aggregates;
  typedef struct { int x; } s_t;
  int p[4], q[4];
  s_t s, t;
  logic eq;
  function automatic int first(int f[4]);
    return f[0];
  endfunction
  aggregate_port u0(.i(p));
  initial begin
    p = q;
    p[0:1] = q[2:3];
    s = t;
    eq = p == q;
    eq = s != t;
    eq = p[0:1] == q[0:1];
    eq = p == '{1, 2, 3, 4};
    eq = first(p);
  end
endmodule

module aggregate_port(input var int i[4]);
endmodule
