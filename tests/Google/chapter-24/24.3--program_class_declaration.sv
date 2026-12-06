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
:name: program_class_declaration
:description: class definition and object instance inside a program
:tags: 24.3
*/

program test;
  class packet;
    rand bit [7:0] data;
    function new();
      data = 8'h0;
    endfunction
  endclass

  packet p;
  initial begin
    p = new();
    $display("%0d", p.data);
  end
endprogram
