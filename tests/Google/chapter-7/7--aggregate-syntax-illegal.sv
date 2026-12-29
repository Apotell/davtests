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
/*
:name: aggregate_syntax_illegal
:description: Clause 7 declarations that the syntax does not allow
:should_fail_because: signing on an unpacked struct and packed dimensions on predefined-width integer types
:tags: 7.2.1 7.4.1
*/

module syntax_top;
  struct signed {bit a; bit b;} s_sg;             // 7.2.1: signing of an unpacked struct
  int [3:0] i_pd;                                 // 7.4.1: packed dimension on int
  byte [1:0] b_pd;                                // 7.4.1: packed dimension on byte
  integer [1:0] g_pd;                             // 7.4.1: packed dimension on integer
endmodule
