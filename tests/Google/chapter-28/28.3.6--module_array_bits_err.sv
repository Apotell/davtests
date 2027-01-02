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
:name: module_array_bits_err
:description: port widths of arrays of module instances, and a reference to one instance of an array
:should_fail_because: too many or too few bits to connect to all the instances of an array shall be considered an error
:tags: 28.3.6
*/

module leaf (input [1:0] p);
endmodule

module leaf2 (input [1:0] p, input q);
endmodule

module top;
  wire [7:0] w8;
  wire [6:0] w7;
  wire [8:0] w9;
  wire [2:0] w3;
  wire [1:0] w2;
  wire y;
  leaf l1[3:0] (w8);               // two bits per instance
  leaf l5[3:0] (w2);               // the same two bits on every instance
  assign y = l1[1].p[0];           // one instance of the array
  leaf l2[3:0] (w7);               // ERR1
  leaf l3[3:0] (w9);               // ERR2
  leaf2 l4[3:0] (w8, w3);          // ERR3
  leaf2 l7[0:3] (.p(w8), .q(w2));  // ERR4
endmodule
