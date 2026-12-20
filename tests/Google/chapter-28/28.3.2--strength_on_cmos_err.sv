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
:name: strength_on_cmos_err
:description: a drive strength on a cmos switch
:should_fail_because: only the gate types of Table 28-2 can have a drive strength specification
:tags: 28.3.2 28.9
*/

module top;
  wire o, d, nc, pc;
  cmos (strong0, strong1) c(o, d, nc, pc);  // ERR
endmodule
