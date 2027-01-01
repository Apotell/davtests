// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: case
:description: A module testing case statement
:tags: 12.5 12.5.3
*/
module case_tb ();
	wire [3:0] a = 0;
	reg [3:0] b = 0;
	always @* begin
		case(a)
			4'h0: b = 12;
			4'h3: b = 4;
			4'hf: b = 8;
			default b = 0;
		endcase
	end
endmodule

// Every case keyword takes every qualifier (IEEE 1800-2023 Sec 12.5.3).
module qualified_case;
	logic [2:0] a;
	int b;
	initial begin
		unique case (a) 0, 1: b = 1; 2: b = 2; endcase
		unique0 case (a) 0, 1: b = 1; 2: b = 2; endcase
		priority case (a) 0, 1: b = 1; 2: b = 2; endcase
		unique casez (a) 3'b00?: b = 1; 3'b0??: b = 2; endcase
		unique0 casez (a) 3'b00?: b = 1; 3'b0??: b = 2; endcase
		priority casez (a) 3'b00?: b = 1; 3'b0??: b = 2; endcase
		unique casex (a) 3'b00x: b = 1; 3'b0xx: b = 2; endcase
		unique0 casex (a) 3'b00x: b = 1; 3'b0xx: b = 2; endcase
		priority casex (a) 3'b00x: b = 1; 3'b0xx: b = 2; endcase
	end
endmodule
