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
:name: if_virtual_parameterized_modport
:description: virtual interfaces of a modport of a parameterized interface
:tags: 25.9
*/

// Checks in this file:
//   CHK1: virtual interface of a modport with an ordered parameter value #(16).mp
//   CHK2: virtual interface of a modport with a named parameter value #(.W(4)).mp
//   CHK3: the same modport without parameter values, for comparison

interface w_if #(parameter int W = 8);
  logic [W-1:0] data;
  logic ready;
  modport mp(input data);
endinterface

module top;
  w_if #(16) u16();
  w_if #(.W(4)) u4();
  w_if u8();
  // CHK1
  virtual w_if #(16).mp v16;
  // CHK2
  virtual w_if #(.W(4)).mp v4;
  // CHK3
  virtual w_if.mp v8;
  initial begin
    v16 = u16;
    v4 = u4;
    v8 = u8;
    $display("%h %h %h", v16.data, v4.data, v8.data);
  end
endmodule

// CHK4: a name in the parameter values is the declaring scope's (23.9), here the module's localparam N
module uses_param;
  localparam int N = 3;
  w_if #(N + 1) u();
  virtual w_if #(N + 1).mp vn;
  initial vn = u;
endmodule
