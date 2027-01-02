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

// Statement labels, block names and end names (IEEE 1800-2023 Sec 9.3.4, 9.3.5).

module top;
  initial lbl: begin : lbl
  end
  initial lbl2: begin : other
  end
  initial lbl3: begin
  end : lbl3
  initial begin : nm
  end
  initial lbl4: fork : fk
  join
  initial lbl5: begin
  end : other5
  initial lbl6: fork
  join : other6
endmodule

// A name at the end that differs from the name at the beginning (9.3.4).
module end_names;
  logic clk, a;
  initial begin : blk7
  end : other7
  initial fork : blk8
  join : other8
  function void f;
  endfunction : g
  task t;
  endtask : u
  covergroup cg @(posedge clk);
  endgroup : cg2
  clocking cb @(posedge clk);
  endclocking : cb2
  property p1;
    a;
  endproperty : p2
  sequence s1;
    a;
  endsequence : s2
endmodule : other_names

class c1;
endclass : c2

interface i1;
endinterface : i2

package k1;
endpackage : k2

program g1;
endprogram : g2

checker h1;
endchecker : h2

primitive u1(output o, input i);
  table
    0 : 0;
    1 : 1;
  endtable
endprimitive : u2

// A labeled statement can be disabled (9.3.5); the disable is legal.
module disable_label;
  logic a;
  initial begin
    lbl_c: #1 a = 0;
    disable lbl_c;
  end
endmodule

// A label cannot appear before end or join (9.3.5): syntax errors.
module label_before_end;
  initial begin
    lbl_d: end
  initial fork
    lbl_e: join
endmodule
