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
:name: program_err_module_calls_program_task
:description: module calls a task declared in a program
:should_fail_because: calling program subroutines from within design modules is illegal and shall result in an error
:tags: 24.5
*/

module top;
  program p;
    task automatic go();
      #1;
    endtask
  endprogram
  initial p.go();  // ERR: design calls a program subroutine
endmodule
