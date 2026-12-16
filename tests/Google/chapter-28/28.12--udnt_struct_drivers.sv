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
:name: udnt_struct_drivers
:description: the struct nettype example of 6.6.7 driven by continuous assignments with and without strengths
:tags: 28.12 6.6.7
*/

typedef struct {
  real field1;
  bit field2;
} T;

function automatic T Tsum(input T driver[]);
  Tsum.field1 = 0.0;
  foreach (driver[i]) Tsum.field1 += driver[i].field1;
endfunction

nettype T wTsum with Tsum;

// Checks in this file:
//   CHK1: two drivers with strengths on a net of the struct nettype wTsum
//   CHK2: a net declaration assignment to a net of wTsum

module top;
  T t1, t2;
  wTsum s;
  // CHK1
  assign (supply0, supply1) s = t1;
  assign (highz0, weak1) s = t2;
  // CHK2
  wTsum s2 = t1;
endmodule
