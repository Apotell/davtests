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
:name: if_named_modport_hides_member_err
:description: an interface variable not listed in the modport is referenced through a named modport port
:should_fail_because: a modport restricts access through a port connection to the objects it lists; I is not in modport mp
:tags: 25.10
*/

interface ebus_i;
  integer I;
  logic Q;
  modport mp (input Q);
endinterface : ebus_i

module sub (ebus_i.mp i);
  initial i.I = 0;
endmodule

module Top;
  ebus_i ebus();
  sub s1(ebus);
endmodule
