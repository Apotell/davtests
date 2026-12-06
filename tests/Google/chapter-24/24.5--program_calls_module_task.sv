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
:name: program_calls_module_task
:description: a program may call a task declared in a design module (it runs in the reactive region set)
:tags: 24.5
*/

module top;
  logic a;
  logic b;
  task T;
    a = b;
    #5;
    b <= 1'b1;
  endtask
  program p;
    initial top.T();
  endprogram
endmodule
