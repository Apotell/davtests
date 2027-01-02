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
:name: user_defined_systf
:description: user-defined system task and system function names, arguments and uses
:tags: 36.3 36.4 36.5
*/

module top;
  logic [7:0] input_bus;
  int x;
  initial begin
    $get_vector("test_vector.pat", input_bus);
    $my_task;
    $My_Task;
    $my$task_2(x);
    $user_defined_system_task_with_a_very_long_name_0123456789_a;
    $user_defined_system_task_with_a_very_long_name_0123456789_b;
    x = $my_func(2);
  end
endmodule
