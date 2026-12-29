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
:name: class_diagrams
:description: class definition, extends, class variable, constraint, constraint ordering, distribution and constraint expression objects of the VPI object model
:tags: 37.31 37.33 37.34 37.38
*/

class base;
  int id;
  function new(int v);
    id = v;
  endfunction
  virtual function void show();
  endfunction
endclass

virtual class shape;
  pure virtual function int area();
endclass

class derived extends base(5);
  rand int x;
  rand int y;
  int arr[4];
  event done;
  constraint c_order { solve x before y; }
  extern constraint c_ext;
  static constraint c_static { y >= 0; }
  constraint c_if { if (x > 3) y == 1; else y == 0; }
  constraint c_impl { x > 5 -> y > 2; }
  constraint c_dist { x dist {0 := 1, [1:3] :/ 2}; }
  constraint c_each { foreach (arr[i]) arr[i] < 10; }
  constraint c_soft { soft y < 10; }
  function void show();
  endfunction
endclass

constraint derived::c_ext { y < 100; }

class param_c #(int W = 8);
  localparam int L = W * 2;
endclass

module top;
  derived d;
  param_c #(4) p;
endmodule
