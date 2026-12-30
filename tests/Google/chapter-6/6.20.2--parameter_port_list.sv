// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: parameter_port_list
:description: parameter port list tests
:tags: 6.20.2
*/
module top #(p = 12);
endmodule

// With a parameter port list, a parameter declared in the module body is local (6.20.1).
module body_local #(parameter int A = 1);
  parameter int B = 2;
endmodule

// Without a parameter port list, a body parameter can be overridden.
module no_port_list;
  parameter int D = 4;
endmodule
