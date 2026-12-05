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
:name: gen_if_multiplier
:description: LRM 27.5 Example 2, a parameterized multiplier that picks its implementation with if-generate
:tags: 27.5
*/

module CLA_multiplier #(parameter a_width = 8, b_width = 8)
  (input [a_width-1:0] a, input [b_width-1:0] b,
   output [a_width+b_width-1:0] product);
endmodule

module WALLACE_multiplier #(parameter a_width = 8, b_width = 8)
  (input [a_width-1:0] a, input [b_width-1:0] b,
   output [a_width+b_width-1:0] product);
endmodule

module multiplier(a,b,product);
  parameter a_width = 8, b_width = 8;
  localparam product_width = a_width+b_width;
  input [a_width-1:0] a;
  input [b_width-1:0] b;
  output [product_width-1:0] product;

  generate
    if((a_width < 8) || (b_width < 8)) begin: mult
      CLA_multiplier #(a_width,b_width) u1(a, b, product);
    end
    else begin: mult
      WALLACE_multiplier #(a_width,b_width) u1(a, b, product);
    end
  endgenerate
endmodule
