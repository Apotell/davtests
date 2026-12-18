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
:name: pkg_param_class_through_import
:description: a parameterized class reached through a wildcard import, an explicit import and an export declares class variables
:tags: 26.3 26.6 8.25
*/

package pc;
  class C #(int W = 4);
    bit [W-1:0] data;
  endclass
endpackage

package pr;
  import pc::*;
  export pc::C;
endpackage

module m;
  import pc::*;
  C #(8) h;
endmodule

module n;
  import pc::C;
  C #(16) g;
endmodule

module o;
  import pr::*;
  C #(2) k;
endmodule
