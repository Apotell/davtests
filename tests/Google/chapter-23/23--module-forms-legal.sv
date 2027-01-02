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
:name: module_forms_legal
:description: legal forms of Clause 23 port connections and hierarchical names
:tags: 23.3.2 23.3.2.1 23.4 23.6
*/

module sub3(input logic a, input logic b, output logic y);
  assign y = a & b;
endmodule

// 23.3.2: "The three forms of named port connections can be mixed."
module mixed_named;
  logic a, b, y;
  sub3 u(.a(a), .b, .*);
endmodule

// 23.3.2.1: "A blank port connection shall represent the situation where the
// port is not to be connected."
module blank_ordered;
  logic s;
  sub3 u(s, , );
endmodule

// 23.4: "The outer name space is visible to the inner module so that any name
// declared there can be used, unless hidden by a local name".
module outer;
  logic o;
  module inner;
    logic x;
    assign x = o;
  endmodule
  inner inner_i();
endmodule

// 23.6: "Named blocks within named blocks and within tasks and functions shall
// create new branches."
module blocks;
  initial begin : b1
    begin : b2
      logic v;
    end
  end
  logic r;
  assign r = blocks.b1.b2.v;
endmodule

// 23.6: a hierarchical name that refers to an instance array is followed by an
// instance select.
module inst_array;
  logic s, w;
  sub3 ua[0:3] (.a(s), .b(s), .y());
  assign w = ua[1].y;
endmodule
