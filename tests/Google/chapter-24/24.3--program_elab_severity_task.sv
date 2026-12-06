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
:name: program_elab_severity_task
:description: elaboration severity system task as a program item ($info, program_generate_item)
:tags: 24.3
*/

program test #(parameter int W = 8);
  if (W > 4) begin : g_check
    $info("W is %0d", W);
  end
endprogram
