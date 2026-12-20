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
:name: assign_highz_pair_err
:description: continuous assignment drive strength (highz0, highz1)
:should_fail_because: the strength combinations (highz0, highz1) and (highz1, highz0) are illegal
:tags: 28.11 10.3.4
*/

module top;
  wire w, a;
  assign (highz0, highz1) w = a;  // ERR
endmodule
