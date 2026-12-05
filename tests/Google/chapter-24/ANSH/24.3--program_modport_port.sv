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
:name: program_modport_port
:description: program port typed by an interface modport
:tags: 24.3
*/

interface bus_if;
  logic req;
  logic gnt;
  modport tb (output req, input gnt);
endinterface

program test (bus_if.tb bus);
  initial bus.req = 1'b1;
endprogram

module top;
  bus_if b ();
  test t (.bus(b.tb));
endmodule
