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
:name: pkg_export_assertion_items
:description: properties, sequences, let declarations and checkers referenced in a package are imported into it and exported by 'export p1::*'
:tags: 26.2 26.3 26.6
*/

package p1;
  property pr(a);
    a;
  endproperty
  sequence sq(a);
    a;
  endsequence
  let le(a) = a + 1;
  checker ck(logic a);
    assert property (a);
  endchecker
endpackage

package p2;
  import p1::*;
  export p1::*;
  property pr2(a);
    pr(a);
  endproperty
  sequence sq2(a);
    sq(a);
  endsequence
  let le2(a) = le(a);
  checker ck2(logic a);
    ck c(a);
  endchecker
endpackage

module m (input logic clk, input logic a);
  import p2::*;
  assert property (@(posedge clk) pr(a));
  assert property (@(posedge clk) sq(a));
  int b = le(1);
  ck c1(a);
endmodule
