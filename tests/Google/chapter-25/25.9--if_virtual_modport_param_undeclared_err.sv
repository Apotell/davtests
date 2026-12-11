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
:name: if_virtual_modport_param_undeclared_err
:description: an undeclared name in the parameter values of a virtual interface type through a modport
:tags: 25.9
*/

// A name in the parameter values of "virtual w_if #(P).mp v" is looked up from the declaration's
// scope (23.9): w_if's own parameter P is not visible there, so P is undeclared in top.
interface w_if #(parameter int N = 8, parameter int P = 2);
  logic [N-1:0] data;
  modport mp(input data);
endinterface

module top;
  virtual w_if #(P).mp v;   // ERR: P is not declared in top
endmodule
