// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: let_construct
:description: let construct test
:tags: 11.12
*/
module top();

logic [3:0] a = 12;
logic [3:0] b = 15;
logic [3:0] c = 7;
logic d;

let op(x, y, z) = |((x | y) & z);

initial begin
	d = op(.x(a), .y(b), .z(c));
end

endmodule

// The scopes that can declare a let, and typed formals (IEEE 1800-2023 Sec 11.12).
let in_unit(x) = x + 1;

package let_package;
  let in_package(x) = x + 1;
endpackage

interface let_interface;
  let in_interface(x) = x + 1;
endinterface

checker let_checker;
  let in_checker(x) = x + 1;
endchecker

module let_scopes;
  let typed(logic [3:0] x, event ev, untyped z = 1'b1) = x + z;
  if (1) begin : g
    let in_generate(x) = x + 1;
  end
  function automatic int f(int y);
    let in_function(x) = x + 1;
    return in_function(y);
  endfunction
  initial begin : blk
    let in_block(x) = x + 1;
  end
endmodule
