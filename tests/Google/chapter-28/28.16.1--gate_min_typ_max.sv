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
:name: gate_min_typ_max
:description: min:typ:max delays on gates and in procedural delay controls (LRM examples)
:tags: 28.16.1
*/

// Checks in this file:
//   CHK1: LRM iobuf: min:typ:max rise, fall and turn-off delays
//   CHK2: LRM procedural min:typ:max delay controls
//   CHK3: min:typ:max values with no ordering relation

module iobuf (io1, io2, dir);
  inout io1, io2;
  input dir;
  // CHK1
  bufif0 #(5:7:9, 8:10:12, 15:18:21) b1 (io1, io2, dir);
  bufif1 #(6:8:10, 5:7:9, 13:17:19) b2 (io2, io1, dir);
endmodule

module clkgen;
  parameter min_hi = 97, typ_hi = 100, max_hi = 107;
  logic clk;
  // CHK2
  always begin
    #(95:100:105) clk = 1;
    #(min_hi:typ_hi:max_hi) clk = 0;
  end
endmodule

module unordered;
  wire o, a;
  // CHK3
  not #(9:5:1) n (o, a);
endmodule
