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
:name: gen_external_names_case
:description: the external names of unnamed blocks of a case-generate and the constructs around it
:tags: 27.6
*/

module top #(parameter int K = 1) ();
  if (K == 0) logic a;
  case (K)
    0: logic b;
    1: logic c;
    default: logic d;
  endcase
  if (K == 1) logic e;
endmodule
