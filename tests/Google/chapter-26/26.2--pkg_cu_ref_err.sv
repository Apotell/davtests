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
:name: pkg_cu_ref_err
:description: a package refers to a variable declared in the compilation-unit scope
:should_fail_because: a package shall not refer to items defined in the compilation-unit scope
:tags: 26.2
*/

int g;

package p;
  int x = g;
  int z = $unit::g;
endpackage

// Legal: the override is written in the compilation unit, not in the package.
package pq;
  class registry #(type T = int);
  endclass
endpackage
class my_test;
  typedef pq::registry #(my_test) type_id;
endclass

// A task, function or enum literal of the compilation-unit scope is a compilation-unit item too.
function int cu_f(); return 1; endfunction
task cu_t(); endtask
typedef enum {CU_A, CU_B} cu_e;
package pf;
  int y = cu_f();
  task g(); cu_t(); endtask
  int w = CU_A;
endpackage

// Legal: an enum literal and a function made visible by import of another package, and a call to a
// function of the package itself.
package q;
  typedef enum {Q_A, Q_B} q_e;
  function int qf(); return 1; endfunction
endpackage
package pi;
  import q::*;
  int v = Q_A;
  int u = qf();
  function int own(); return 1; endfunction
  int o = own();
endpackage

// A DPI import declared in the compilation-unit scope is an item of that scope as well.
import "DPI-C" function int cu_dpi();
package pd;
  int d = cu_dpi();
endpackage
