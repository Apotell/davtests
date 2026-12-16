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
:name: gate_four_delays_err
:description: four delays on a bufif0 gate
:should_fail_because: a gate delay has at most three values (rise, fall, turn-off)
:tags: 28.16 28.6
*/

module top;
  wire o, a, en;
  bufif0 #(1, 2, 3, 4) b(o, a, en);  // ERR
endmodule
