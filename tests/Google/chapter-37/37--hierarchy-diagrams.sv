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

/*
:name: hierarchy_diagrams
:description: interface, modport, program, module, scope, IO declaration, port, net, named event, continuous assignment and process objects of the VPI object model
:tags: 37.3.2 37.3.3 37.5 37.6 37.7 37.9 37.12 37.13 37.14 37.16 37.27 37.47 37.62 37.63
*/

interface bus_if(input logic clk);
  logic [7:0] data;
  logic valid;
  modport master(output data, output valid);
  modport slave(input data, input valid);
endinterface

program prog(input logic clk);
  initial begin end
endprogram

module top(input wire a, output logic b, inout wire [3:0] c);
  wire w;
  event ev;
  assign w = a;
  always_comb b = a;
  initial begin : blk
    event inner;
    -> ev;
  end
endmodule
