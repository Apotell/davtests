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
:name: gate_in_generate
:description: a gate or switch of each column of Table 28-1 declared inside if, for and case generate blocks
:tags: 28.3.1 27.5 27.4
*/

// Checks in this file:
//   CHK1: n_input (xor) and n_output (not) gates in an if-generate block
//   CHK2: three-state (bufif1) and pull (pullup) gates in a loop-generate block
//   CHK3: MOS (cmos) and bidirectional (rtranif0) switches in a case-generate block

module top #(parameter int N = 2, parameter bit SEL = 1, parameter int K = 1);
  wire [N-1:0] o, a, b;
  wire en, nc, pc, io1, io2, p;
  // CHK1
  if (SEL) begin : g_if
    xor gx(o[0], a[0], b[0]);
    not gn(o[1], a[1]);
  end
  // CHK2
  for (genvar i = 0; i < N; i++) begin : g_for
    bufif1 gb(o[i], a[i], en);
    pullup gp(p);
  end
  // CHK3
  case (K)
    1: begin : g_case
      cmos gc(io1, a[0], nc, pc);
      rtranif0 gt(io1, io2, en);
    end
  endcase
endmodule
