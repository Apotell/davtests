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
:name: program_calls_other_program
:description: a program may call a subroutine declared in another program
:tags: 24.5
*/

module top;
  program p1;
    function int value();
      return 3;
    endfunction
  endprogram
  program p2;
    initial $display("%0d", p1.value());
  endprogram
endmodule
