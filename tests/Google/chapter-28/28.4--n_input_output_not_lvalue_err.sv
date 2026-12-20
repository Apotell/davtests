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
:name: n_input_output_not_lvalue_err
:description: an and gate whose output is an operation and an xor gate whose output is a constant
:should_fail_because: the first terminal of an n-input gate is the output, an output_terminal, which is a net_lvalue
:tags: 28.4 28.3.6
*/

module top;
  wire a, b;
  and g1(a & b, a, b);  // ERR1
  xor g2(1'b0, a, b);  // ERR2
endmodule
