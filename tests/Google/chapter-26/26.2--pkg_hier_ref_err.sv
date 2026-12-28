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
:name: pkg_hier_ref_err
:description: a function in a package uses a hierarchical reference into a module
:should_fail_because: items within packages shall not have hierarchical references to identifiers except those created within the package or made visible by import
:tags: 26.2
*/

module top;
  int s;
endmodule

package p;
  function int f();
    return top.s;
  endfunction
endpackage

// A call through the name of a module is a hierarchical reference too.
module top2;
  function int hf(); return 1; endfunction
  task ht(); endtask
endmodule
package p2;
  function int g(); return top2.hf(); endfunction
  task k(); top2.ht(); endtask
endpackage
