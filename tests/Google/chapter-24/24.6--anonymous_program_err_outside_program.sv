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
:name: anonymous_program_err_outside_program
:description: a module uses a class and calls a task declared in an anonymous program of the compilation unit
:should_fail_because: the items of an anonymous program are accessible only to programs
:tags: 24.6
*/

program;
  task automatic pause(int n);
    repeat (n) #1;
  endtask
  class item;
    int id;
  endclass
endprogram

module top;
  item x;            // ERR: class of an anonymous program used outside any program
  initial pause(2);  // ERR: task of an anonymous program called outside any program
endmodule
