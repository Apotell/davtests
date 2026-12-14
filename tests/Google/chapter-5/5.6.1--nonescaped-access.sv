// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: nonescaped-access
:description: Escaped identifiers can be referenced by nonescaped name
:tags: 5.6.1
*/
`default_nettype none
module identifiers();

  reg \cpu3 ;
  wire reference_test;

  assign reference_test = cpu3;

endmodule

// A design element declared with an escaped name is named without the
// backslash and the terminating white space; both spellings instantiate it.
primitive \cpu_and (output o, input a, b);
  table
    0 ? : 0 ;
    ? 0 : 0 ;
    1 1 : 1 ;
  endtable
endprimitive

interface \cpu_if ;
  logic r;
  modport \mp (input r);
endinterface

// An escaped keyword is a user-defined identifier: \and is a primitive named
// and, while a plain and is still the built-in gate.
primitive \and (output o, input a, b);
  table
    0 ? : 0 ;
    ? 0 : 0 ;
    1 1 : 1 ;
  endtable
endprimitive

package \cpu_pkg ;
  typedef logic [3:0] nibble_t;
endpackage

module port_user(\cpu_if .mp p);
endmodule

checker \cpu_chk (logic a);
endchecker

module users();
  wire o1, o2, a, b;
  \cpu_and g1 (o1, a, b);
  cpu_and g2 (o2, a, b);
  \cpu_if i1 ();
  cpu_if i2 ();
  \cpu_chk c1 (a);
  wire o3, o4;
  \and g3 (o3, a, b);
  and g4 (o4, a, b);
  \cpu_pkg ::nibble_t n1;
  cpu_pkg::nibble_t n2;
endmodule
