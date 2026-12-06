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
:name: if_param_modport_expr
:description: an interface parameter is used in a modport expression
:tags: 25.8
*/

interface w_if #(W = 8);
  logic [15:0] r;
  modport lo (output .P(r[W-1:0]));
endinterface : w_if

module top;
  w_if u();
endmodule
