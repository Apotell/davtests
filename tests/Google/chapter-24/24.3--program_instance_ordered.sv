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
:name: program_instance_ordered
:description: program instantiated with ordered port connections
:tags: 24.3
*/

program test (input logic a, output logic b);
  initial b = a;
endprogram

module top;
  logic x;
  logic y;
  test t (x, y);
endmodule
