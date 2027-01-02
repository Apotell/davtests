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
:name: directive_syntax_illegal
:description: recursive macros, an unterminated string in an ignored block and broken directives
:tags: 22.5.1 22.6 22.7
:should_fail_because: each marked line breaks a rule of Clause 22
*/

`define REC (`REC + 1)
`define IND_A (`IND_B)
`define IND_B (`IND_A)

module m_macros;
  localparam int P1 = `REC;
  localparam int P2 = `IND_A;
`ifdef UNDEFINED_MACRO
  initial $display("unterminated);
`endif
endmodule

`timescale 1ns / `celldefine 1ps
`timescale 1ns
/ 1ps
