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
:name: fig28_4_weak_x
:description: the circuit of Figure 28-4: a weak 1 and a weak 0 driving one net
:tags: 28.12.2
*/

module top;
  logic one = 1'b1, zero = 1'b0;
  wire y;
  buf (weak0, weak1) w1(y, one), w0(y, zero);
endmodule
