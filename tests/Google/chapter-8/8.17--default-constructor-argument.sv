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

// The default keyword in a constructor argument list, in super.new() and in an extends specifier
// (IEEE 1800-2023 Sec 8.17). Every declaration below is legal.

class A;
  function new(int a, int b = 2); endfunction
endclass
class B extends A;
  function new(default, int c = 3);
    super.new(default);
  endfunction
endclass
class D extends A(default);
endclass
