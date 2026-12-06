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
:name: program_err_always_latch
:description: always_latch procedure inside a program
:should_fail_because: a program shall not contain always procedures (always_latch is an always procedure, 9.2.2)
:tags: 24.3
*/

program test (input logic en, input logic d, output logic q);
  always_latch if (en) q <= d;  // ERR: always_latch in a program
endprogram
