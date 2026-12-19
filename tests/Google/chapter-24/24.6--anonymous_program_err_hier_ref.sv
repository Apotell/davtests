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
:name: anonymous_program_err_hier_ref
:description: anonymous program function with a hierarchical reference to another program scope
:should_fail_because: anonymous programs shall not contain hierarchical references to other program scopes
:tags: 24.6
*/

program other;
  int value;
endprogram

package pkg;
  program;
    function int peek();
      return other.value;  // ERR: hierarchical reference to another program scope
    endfunction
  endprogram
endpackage

package pkg2;
  program;
    class reader;
      function int get();
        return other.value;  // ERR: a method of a class of an anonymous program, same rule
      endfunction
    endclass
    class box;
      int value;
    endclass
    function int unbox(box b);
      return b.value;  // Legal: b is a class handle, b.value a member select
    endfunction
  endprogram
endpackage

program callee;
  function int f(); return 1; endfunction
  task t(); endtask
endprogram

package pkg3;
  program;
    function int call_f();
      return callee.f();  // ERR: call into another program scope
    endfunction
    task call_t();
      callee.t();  // ERR: call into another program scope
    endtask
    function int rooted_call();
      return $root.callee.f();  // ERR: same, through $root
    endfunction
    function int rooted_value();
      return $root.other.value;  // ERR: same, through $root
    endfunction
  endprogram
endpackage
