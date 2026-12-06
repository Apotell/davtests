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
:name: program_clocking_block
:description: program with a clocking block and a default clocking (programs with clocking blocks, 24.1)
:tags: 24.3
*/

program test (input logic clk, input logic [7:0] data, output logic valid);
  default clocking cb @(posedge clk);
    input data;
    output valid;
  endclocking

  initial begin
    @(cb);
    cb.valid <= 1'b1;
  end
endprogram
