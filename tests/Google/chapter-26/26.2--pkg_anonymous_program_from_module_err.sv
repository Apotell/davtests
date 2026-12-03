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
:name: pkg_anonymous_program_from_module_err
:description: a module calls a function declared in an anonymous program of a package
:should_fail_because: identifiers declared inside an anonymous program cannot be referenced outside any program block
:tags: 26.2 24.6
*/

package p;
  program;
    function int f();
      return 1;
    endfunction
  endprogram
endpackage

module top;
  int x = p::f();
endmodule
