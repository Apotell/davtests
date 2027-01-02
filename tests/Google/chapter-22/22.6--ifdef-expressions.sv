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
:name: ifdef_expressions
:description: ifdef macro expressions
:tags: 22.6
*/

`define DEF0 0
`define DEF1

module top;
`ifdef (DEF0 && DEF1)
  wire w4;
`endif
`ifdef (DEF0 && DEF2)
  wire wa;
`elsif (!DEF0 || !DEF1)
  wire wb;
`else
  wire w5;
`endif
`ifndef (DEF0 -> DEF2)
  wire w6;
`endif
`ifdef (DEF2 <-> DEF3)
  wire w7;
`endif
endmodule
