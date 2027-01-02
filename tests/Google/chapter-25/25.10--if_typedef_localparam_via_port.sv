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
:name: if_typedef_localparam_via_port
:description: a typedef and a localparam of an interface are used through a modport port that cannot list them
:tags: 25.10
*/

interface ebus_i;
  typedef enum {Y, N} choice;
  choice Q;
  localparam True = 1;
  modport mp (input Q);
endinterface : ebus_i

module sub (interface.mp i);
  typedef i.choice yes_no;
  yes_no P;
  int t;
  assign P = i.Q;
  initial t = i.True;
endmodule

module Top;
  ebus_i ebus();
  sub s1(ebus.mp);
endmodule

// The same typedef and localparam reached through a port of a named interface with a modport
interface ebus_named_i;
  typedef enum {Y, N} choice;
  choice Q;
  localparam True = 1;
  modport mp(input Q);
endinterface

module sub_named(ebus_named_i.mp i);
  typedef i.choice yes_no;
  yes_no P;
  int t;
  assign P = i.Q;
  initial t = i.True;
endmodule

module TopNamed;
  ebus_named_i eb();
  sub_named s1(eb.mp);
endmodule
