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
:name: rtranif0_strength_err
:description: an rtranif0 switch declared with a drive strength
:should_fail_because: resistive switches reduce the strength of the signals they pass and take no drive strength
:tags: 28.14 28.3.2
*/

module top;
  wire a, b, en;
  rtranif0 (pull0, pull1) r(a, b, en);  // ERR
endmodule
