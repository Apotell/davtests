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
:name: program_continuous_assign
:description: continuous assignment inside a program (example of 24.3.2)
:tags: 24.3.2
*/

module m;
  logic r;
  wire dw1, dw2;
  initial begin
    r = 0;
    #10 r = 1;
  end
  assign dw1 = r;
  p p_i (dw2, dw1);
  always @(dw2) $display("dw2 is %b", dw2);
endmodule

program p (output pw2, input pw1);
  assign pw2 = pw1;
endprogram
