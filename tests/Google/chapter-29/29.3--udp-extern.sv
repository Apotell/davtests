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
:name: udp_extern
:description: an extern non-ANSI UDP declaration followed by its (.*) definition
:tags: 29.3 23.5
:top_module: top
*/

extern primitive ext_nonansi (o, a, b);

module top (input a, b, output y);
  ext_nonansi u1 (y, a, b);
endmodule

primitive ext_nonansi (.*);
  output o;
  input a, b;
  table
    0 0 : 0 ;
    1 ? : 1 ;
    x 0 : x ;
  endtable
endprimitive
