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
:name: pkg_items
:description: a package declares a parameter, a localparam, a variable, a net, a type, a task, a function and a class
:tags: 26.2
*/

package p;
  parameter int P = 4;
  localparam int L = P + 1;
  int v = 7;
  wire w;
  typedef enum { RED, GREEN } color_t;
  task t(input int a);
  endtask
  function int f(int a);
    return a + L;
  endfunction
  class C;
    int m;
  endclass
endpackage
