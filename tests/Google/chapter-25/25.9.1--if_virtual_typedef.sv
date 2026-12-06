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
:name: if_virtual_typedef
:description: a typedef of a virtual interface type is used as a task argument type
:tags: 25.9.1
*/

interface SyncBus;
  logic a;
endinterface : SyncBus

module top;
  typedef virtual SyncBus VI;
  SyncBus b1();
  task do_it(VI v);
  endtask
  initial do_it(b1);
endmodule
