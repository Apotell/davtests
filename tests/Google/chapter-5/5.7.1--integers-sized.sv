// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: integers-sized
:description: Integer literal constants
:tags: 5.7.1
*/
`define W 8
`define BASE 'h
`define DIGITS FF
module top();
  logic  [3:0] a;
  logic  [4:0] b;
  logic [ 2:0] c;
  logic [11:0] d;
  logic [15:0] e;
  logic  [7:0] f;
  logic  [7:0] g;
  logic  [7:0] h;

  initial begin
    a = 4'b1001; // is a 4-bit binary number
    b = 5'D3;    // is a 5-bit decimal number
    c = 3'b01x;  // is a 3-bit number with the least
                 // significant bit unknown
    d = 12'hx;   // is a 12-bit unknown number
    e = 16'hz;   // is a 16-bit high-impedance number
    f = `W'hFF;  // the size comes from a macro
    g = 8`BASE FF; // the base comes from a macro
    h = 8'h`DIGITS; // the digits come from a macro
  end

endmodule
