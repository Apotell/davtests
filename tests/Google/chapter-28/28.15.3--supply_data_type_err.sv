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
:name: supply_data_type_err
:description: supply0 and supply1 nets declared with a real and a 2-state data type
:should_fail_because: a net shall have a 4-state integral data type (or an unpacked aggregate of them)
:tags: 28.15.3 6.7.1
*/

module top;
  supply0 shortreal g;  // ERR1
  supply1 bit [1:0] v;  // ERR2
  supply0 logic [1:0] l;
endmodule
