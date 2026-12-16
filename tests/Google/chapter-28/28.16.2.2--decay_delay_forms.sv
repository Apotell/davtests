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
:name: decay_delay_forms
:description: charge decay times given by parameters, an expression, min:typ:max values and for a declaration list
:tags: 28.16.2.2 28.16.1
*/

// Checks in this file:
//   CHK1: parameters for the rise, fall and decay delays
//   CHK2: an expression for the decay time
//   CHK3: min:typ:max delays
//   CHK4: one decay time for a declaration list

module top;
  parameter RISE = 2, FALL = 3, DECAY = 100;
  // CHK1
  trireg #(RISE, FALL, DECAY) tp;
  // CHK2
  trireg (large) #(1, 1, DECAY * 2) te;
  // CHK3
  trireg #(1:2:3, 4:5:6, 70:80:90) tm;
  // CHK4
  trireg (small) [7:0] #(0, 0, 25) tv1, tv2;
endmodule
