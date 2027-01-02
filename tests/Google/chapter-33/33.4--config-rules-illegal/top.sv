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

// Design cells for the configurations of this folder (library lib1).

module top;
  parameter WIDTH = 8;
  function int f(int x);
    return x;
  endfunction
  bot u1();
  bot u2();
  bot u3();
  bot u4();
endmodule

module bot #(parameter W = 1);
  leaf b1();
endmodule

module leaf;
endmodule
