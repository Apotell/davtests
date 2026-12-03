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
:name: pkg_import_hier_ref_err
:description: a hierarchical reference names an identifier that the target scope only imports
:should_fail_because: an imported identifier shall not be visible outside the importing scope by hierarchical reference into that scope
:tags: 26.3
*/

package p;
  int x;
endpackage

module child;
  import p::*;
  int y = x;
endmodule

module top;
  child c();
  int z = c.x;
endmodule
