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
:name: program_lifetime_automatic
:description: program declared with the automatic lifetime (program [ lifetime ] program_identifier); data declared in its body is still static and local to the program
:tags: 24.3
*/

program automatic test;
  function int twice(int x);
    int y;
    y = 2 * x;
    return y;
  endfunction
  initial $display("%0d", twice(3));
  typedef enum {IDLE, BUSY} state_t;
  int count;
  state_t state;
  task bump();
    state = BUSY;
    count = count + 1;
  endtask
endprogram
