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
:name: anonymous_program_class_constructor
:description: out-of-block class constructor declared in an anonymous program
:tags: 24.6
*/

program;
  class item;
    int id;
    extern function new(int i);
  endclass
  function item::new(int i);
    id = i;
  endfunction
endprogram

program test;
  item x;
  initial x = new(1);
endprogram
