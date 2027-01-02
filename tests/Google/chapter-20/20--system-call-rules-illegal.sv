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
:name: system_call_rules_illegal
:description: calls of Clause 20 system functions and tasks that break a rule of the standard
:should_fail_because: each marked call breaks a "shall" or "is an error" rule of Clause 20
:tags: 20.6.1 20.6.2 20.7 20.7.1 20.9 20.11 20.14.1 20.16 20.16.3
*/

module other;
  int q;
endmodule

interface class IC;
endclass

module top;
  typedef int int_q_t[$];
  typedef int dq_t[];
  int r;
  real x, rs;
  IC h;
  int da [3][];
  logic [0:3] mem [0:3];
  logic [0:3] in_t;
  wire [0:3] wo;
  logic [3:0] md [3:0];
  logic [3:0] di, do_;

  function automatic int_q_t f();
    return {};
  endfunction

  localparam string s = $typename(other.q);  // 20.6.1: hierarchical reference
  initial begin
    r = $bits(f());                       // 20.6.2: function returning a queue
    r = $bits(dq_t);                      // 20.6.2: dynamically sized type identifier
    r = $bits(h);                         // 20.6.2: interface class object
    r = $size(dq_t);                      // 20.7: dynamically sized type identifier
    r = $size(da, 2);                     // 20.7.1: dimension 2 is variable-sized
    r = $countones(x);                    // 20.9: real is not a bit-stream type
    $assertcontrol(1.5);                  // 20.11: control_type is not an integer expression
    r = $random(rs);                      // 20.14.1: seed is not an integral variable
    $async$and$array(mem, in_t, wo);      // 20.16: output term is a net
    $async$and$array(md, di, do_);        // 20.16.3: descending ranges
  end
endmodule
