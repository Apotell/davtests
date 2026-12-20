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
:name: gate_output_variable_err
:description: variables connected to a gate output and to a tran terminal
:should_fail_because: output and inout terminals of gates and switches are net_lvalues, so they cannot be variables
:tags: 28.3.6 28.8
*/

module top;
  logic l1, l2;
  wire a, b, w;
  and g(l1, a, b);  // ERR1
  tran t(w, l2);  // ERR2
endmodule
