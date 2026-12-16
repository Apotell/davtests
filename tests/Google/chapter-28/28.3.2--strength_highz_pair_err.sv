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
:name: strength_highz_pair_err
:description: drive strength (highz0, highz1) on an and gate
:should_fail_because: the strength specifications (highz0, highz1) and (highz1, highz0) are invalid (no drive_strength form allows them)
:tags: 28.3.2
*/

module top;
  wire o, a, b;
  and (highz0, highz1) g(o, a, b);  // ERR
endmodule
