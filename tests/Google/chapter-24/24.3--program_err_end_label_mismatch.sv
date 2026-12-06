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
:name: program_err_end_label_mismatch
:description: endprogram end label that does not match the program name
:should_fail_because: the identifier after endprogram must be the name of the program
:tags: 24.3
*/

program test;
  initial $display("x");
endprogram : other  // ERR: end label is not the program name
