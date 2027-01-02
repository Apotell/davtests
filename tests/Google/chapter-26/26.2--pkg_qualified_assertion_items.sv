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
:name: pkg_qualified_assertion_items
:description: a property, a sequence and a checker of a package referenced by fully resolved name (package_scope)
:tags: 26.2 26.3
*/

package p;
  property pr(a);
    a;
  endproperty
  sequence sq(a);
    a;
  endsequence
  checker ck(logic a, logic clk);
    assert property (@(posedge clk) a);
  endchecker
endpackage

module m(input logic clk, input logic a);
  assert property (@(posedge clk) p::pr(a));
  assert property (@(posedge clk) p::sq(a));
  p::ck c(a, clk);
endmodule
