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
:name: label_before_end
:description: a statement label before end and before join
:should_fail_because: 9.3.5 says a label cannot appear before end, join, join_any or join_none
:tags: 9.3.5
*/

module label_before_end;
  logic a;
  initial begin
    a = 1;
    lx: end
  initial fork
    a = 0;
  ly: join
endmodule
