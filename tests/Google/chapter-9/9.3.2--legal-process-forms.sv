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

// Legal uses of processes (IEEE 1800-2023 Sec 9.2, 9.3.2, 9.3.4, 9.3.5, 9.4.2.4, 9.4.4).

module fork_ref;
  task automatic t(ref int x);
    fork
      automatic int y = x;          // a by-reference argument in the initializer of a fork variable (9.3.2)
      begin
        $display(y);
      end
    join_none
  endtask
endmodule

module sequence_event;
  logic clk, a, w;
  sequence s(x);
    @(posedge clk) x ##1 a;
  endsequence
  initial @(s(w)) $display("ok");   // a sequence instance with a static argument (9.4.2.4)
endmodule

module legal_controls;
  logic a, b, d, clk;
  logic [1:0] e;
  process p;
  always_comb e[0] = b;             // each always_comb writes its own bit of e (9.2.2.2)
  always_comb e[1] = b;
  always_ff @(posedge clk iff d == 0 or posedge d)
    a <= d;                         // one event control, with iff and or (9.2.2.4)
  final $display("done");           // no timing control in final (9.2.3)
  initial p = process::self();      // a handle to the current process (9.7)
endmodule

module labels_and_scopes;
  logic a, clk;
  sequence s2;
    @(posedge clk) a;
  endsequence
  initial begin
    lbl_a: a = 1;                   // a label before a procedural statement (9.3.5)
  end
  initial begin
    int x;                          // an unnamed block with a declaration is a scope (9.3.4)
    x = 1;
  end
  initial begin : nb
    int y;                          // a variable of a block in a module is static (9.3.4)
    y = 2;
  end
  initial wait (s2.triggered) $display("s2");  // wait on the triggered method of a sequence (9.4.4)
  function void f;
  endfunction : f                   // matching names at the end (9.3.4)
  task t;
  endtask : t
  covergroup cg @(posedge clk);
  endgroup : cg
  clocking cb @(posedge clk);
  endclocking : cb
  property p1;
    a;
  endproperty : p1
  sequence s3;
    a;
  endsequence : s3
endmodule : labels_and_scopes

class named_class;
endclass : named_class

interface named_if;
endinterface : named_if

package named_pkg;
endpackage : named_pkg

program named_prog;
endprogram : named_prog

checker named_chk;
endchecker : named_chk

primitive named_udp(output o, input i);
  table
    0 : 0;
    1 : 1;
  endtable
endprimitive : named_udp

module many_procs;                  // any number of initial and always procedures (9.2)
  logic a, b, c, d, e;
  initial a = 0;
  initial b = 0;
  initial c = 0;
  always #1 a = ~a;
  always @(a) b = a;
  always @(b) c = b;
  always_comb d = a & b;
  always_latch if (a) e <= b;
  final $display(d);
endmodule

module comb_latch;                  // always_comb that infers a latch: a warning, not an error (9.2.2.2)
  logic en, d, q, r;
  always_comb if (en) q = d;        // warning: q keeps its value when en is 0
  always_comb begin
    r = 0;                          // assigned on every path: no latch
    if (en) r = d;
  end
endmodule
