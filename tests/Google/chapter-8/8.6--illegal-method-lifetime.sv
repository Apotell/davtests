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

// IEEE 1800-2023 Sec 8.6: "The lifetime of methods declared as part of a class type shall be
// automatic. It shall be illegal to declare a class method with a static lifetime." Sec 8.10:
// "task static t2()" is illegal, while "static task t1()" (the static method qualifier) is a static
// method with automatic lifetime. The rule applies to out-of-block bodies too (Sec 8.24). A static
// lifetime on a task or function outside a class is legal (Sec 6.21).

module top;
  class TwoTasks;
    static task t1(); endtask
    task static t2(); endtask
    function static int f(); return 0; endfunction
    static task static t3(); endtask
    task automatic t4(); endtask
    static function int sf(); return 0; endfunction
    extern task t5();
    extern function int g();
  endclass

  task static TwoTasks::t5(); endtask
  function static int TwoTasks::g(); return 0; endfunction

  task static mt(); endtask
  function static int mf(); return 0; endfunction
endmodule
