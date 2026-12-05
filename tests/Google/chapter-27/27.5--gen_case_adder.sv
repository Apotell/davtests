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
:name: gen_case_adder
:description: LRM 27.5 Example 3, a case-generate that picks an adder by width
:tags: 27.5
*/

module adder_1bit (output co, sum, input a, b, ci); endmodule
module adder_2bit (output co, output [1:0] sum, input [1:0] a, b, input ci); endmodule
module adder_cla #(parameter W = 4)
  (output co, output [W-1:0] sum, input [W-1:0] a, b, input ci); endmodule

module adder_top #(parameter WIDTH = 4)
  (output co, output [WIDTH-1:0] sum, input [WIDTH-1:0] a, b, input ci);
  generate
    case (WIDTH)
      1: begin: adder
        adder_1bit x1(co, sum, a, b, ci);
      end
      2: begin: adder
        adder_2bit x1(co, sum, a, b, ci);
      end
      default:
        begin: adder
          adder_cla #(WIDTH) x1(co, sum, a, b, ci);
        end
    endcase
  endgenerate
endmodule
