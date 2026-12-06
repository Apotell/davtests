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
:name: pkg_wildcard_example3
:description: a function call before a wildcard import binds to the function declared later in the outer scope
:tags: 26.3
*/

package p;
  function int f();
    return 1;
  endfunction
endpackage

module top;
  int x;
  if (1) begin : b
    initial x = f();
    import p::*;
  end
  function int f();
    return 1;
  endfunction
endmodule
