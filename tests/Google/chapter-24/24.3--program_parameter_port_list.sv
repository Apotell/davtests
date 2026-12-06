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
:name: program_parameter_port_list
:description: program with a parameter port list, overridden at instantiation
:tags: 24.3
*/

program test #(parameter int W = 4) (input logic [W-1:0] d);
  initial $display("W=%0d d=%0d", W, d);
endprogram

module top;
  logic [7:0] d;
  test #(.W(8)) t (.d(d));
endmodule
