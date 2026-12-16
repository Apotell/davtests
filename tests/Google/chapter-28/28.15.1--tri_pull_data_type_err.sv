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
:name: tri_pull_data_type_err
:description: tri0 and tri1 nets declared with a real and a 2-state data type
:should_fail_because: a net shall have a 4-state integral data type (or an unpacked aggregate of them)
:tags: 28.15.1 6.7.1
*/

module top;
  tri0 real r;  // ERR1
  tri1 bit b;  // ERR2
  tri0 logic [1:0] l;
  tri1 integer i;
endmodule
