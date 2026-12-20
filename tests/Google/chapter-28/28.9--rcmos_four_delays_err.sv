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
:name: rcmos_four_delays_err
:description: an rcmos switch with four delays
:should_fail_because: the delay specification of a CMOS switch shall be zero, one, two, or three delays
:tags: 28.9 28.3.3
*/

module top;
  wire w, d, nc, pc;
  rcmos #(1, 2, 3, 4) g(w, d, nc, pc);  // ERR
endmodule
