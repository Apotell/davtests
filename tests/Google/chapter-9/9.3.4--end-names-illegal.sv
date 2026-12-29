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
:name: end_names_illegal
:description: a name after an end keyword that differs from the name of the construct
:should_fail_because: 9.3.4 requires the name after the end keyword to match
:tags: 9.3.4
*/

package pk;
endpackage : pkx

class cl;
endclass : clx

checker ck;
endchecker : ckx

primitive pr (output o, input i);
  table
    0 : 0;
    1 : 1;
  endtable
endprimitive : prx

module m(input logic clk);
  function void fn;
  endfunction : fnx
  task tk;
  endtask : tkx
  sequence sq;
    @(posedge clk) 1;
  endsequence : sqx
  property pp;
    @(posedge clk) 1;
  endproperty : ppx
  covergroup cg @(posedge clk);
  endgroup : cgx
  clocking cb @(posedge clk);
  endclocking : cbx
endmodule

config cfg;
  design m;
endconfig : cfgx
