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
:name: vpi_property_routines
:description: VPI routines that read properties, over a compiled design
:tags: 38.2 38.6 38.11
*/

module top;
  timeunit 1ns;
  timeprecision 10ps;
  wire signed [7:0] s;
  wire [3:0] u;
endmodule

module other;
  timeunit 1us;
  timeprecision 1ps;
endmodule
