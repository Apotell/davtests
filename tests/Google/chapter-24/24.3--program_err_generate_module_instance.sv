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
:name: program_err_generate_module_instance
:description: module instance inside a generate block of a program
:should_fail_because: a program_generate_item shall not include any item that is illegal in a program (footnote 5 of Syntax 24-1)
:tags: 24.3
*/

module leaf;
endmodule

program test;
  if (1) begin : g_one
    leaf u_leaf ();  // ERR: module instance in a program generate block
  end
endprogram
