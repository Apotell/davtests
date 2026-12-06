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
