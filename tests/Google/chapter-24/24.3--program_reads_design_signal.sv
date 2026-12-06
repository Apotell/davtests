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
:name: program_reads_design_signal
:description: program reading a design signal (a module variable) through a hierarchical name
:tags: 24.3
*/

module top;
  logic flag;
  initial flag = 1'b1;
  program p;
    initial #1 $display("%b", top.flag);
  endprogram
endmodule
