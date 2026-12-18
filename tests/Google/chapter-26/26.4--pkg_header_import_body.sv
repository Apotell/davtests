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
:name: pkg_header_import_body
:description: a package constant and function imported in a module header are used in the module body
:tags: 26.4
*/

package p;
  localparam int K = 3;
  function int twice(int v);
    return 2 * v;
  endfunction
endpackage

module m import p::*; (input var int a);
  int y = K;
  int z = twice(a);
endmodule
