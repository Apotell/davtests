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
:name: rtran_vector_err
:description: rtran and rtranif1 terminals connected to a vector net and a part-select
:should_fail_because: the bidirectional terminals of rtran, rtranif1 and rtranif0 shall be connected only to scalar nets or bit-selects of vector nets
:tags: 28.8
*/

module top;
  wire [3:0] p, q;
  wire en;
  rtran r1(p, q);  // ERR1
  rtranif1 r2(p[1:0], q[1:0], en);  // ERR2
endmodule
