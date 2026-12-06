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
:name: program_err_signal_ref_from_module
:description: module reads a program variable through a hierarchical name
:should_fail_because: references to program signals from outside any program block shall be an error
:tags: 24.3
*/

module top;
  program p;
    int value;
    initial value = 1;
  endprogram
  initial #1 $display("%0d", p.value);  // ERR: program signal referenced from a module
endmodule
