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
:name: if_hier_undeclared_member_err
:description: a hierarchical reference names a member that the interface does not declare
:should_fail_because: the hierarchical reference Top.ebus.J does not resolve; interface ebus_i declares no J
:tags: 25.10
*/

interface ebus_i;
  integer I;
endinterface : ebus_i

module sub;
  initial Top.ebus.J = 0;
endmodule

module Top;
  ebus_i ebus();
  sub s1();
endmodule
