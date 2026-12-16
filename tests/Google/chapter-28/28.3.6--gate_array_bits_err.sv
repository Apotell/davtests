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
:name: gate_array_bits_err
:description: gate array terminals with too many or too few bits
:should_fail_because: too many or too few bits to connect to all the instances of an array shall be considered an error
:tags: 28.3.6
*/

module top;
  wire [4:0] o5;
  wire [3:0] o4, a4;
  wire [2:0] a3;
  wire en;
  bufif0 ar[3:0](o5, a4, en);  // ERR1
  bufif1 br[3:0](o4, a3, en);  // ERR2
endmodule
