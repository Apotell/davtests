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
:name: sdf_annotate
:description: $sdf_annotate called with the argument forms of Syntax 32-1
:tags: 32.6 32.9
*/

module sub;
endmodule

module top;
  sub u1();
  sub ua[0:1]();
  string s = "top.sdf";
  reg [8*7:1] f = "top.sdf";

  // sdf_file only; the module containing the call is annotated
  initial $sdf_annotate("top.sdf");
  // a module instance as the scope to annotate
  initial $sdf_annotate("top.sdf", u1);
  // a string variable as sdf_file and an element of an instance array
  initial $sdf_annotate(s, ua[1]);
  // an integral variable as sdf_file, module_instance and config_file left out
  initial $sdf_annotate(f, , , "sdf.log");
  // all seven arguments
  initial $sdf_annotate("top.sdf", u1, "cfg.txt", "sdf.log", "MAXIMUM", "1.6:1.4:1.2", "FROM_MTM");
endmodule
