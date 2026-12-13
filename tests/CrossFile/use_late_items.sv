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

// Compiled before late_items.sv, in one compilation unit: nibble_t and late_b are used before they are
// declared. The task below is the example of IEEE 1800-2023 Sec 3.12.1, within one file; f is called
// before its declaration, which is legal for a task or function name (Sec 23.8.1).

module late_top(output logic [3:0] y, output bit z);
  nibble_t n;
  assign y = n;
  assign z = late_b;
endmodule

task t;
  int x;
  x = 5 + b;
  x = 5 + $unit::b;
  x = f();
endtask

bit b;

function int f();
  return 1;
endfunction
