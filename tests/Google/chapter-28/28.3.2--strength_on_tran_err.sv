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
:name: strength_on_tran_err
:description: drive strength on a tranif1 switch
:should_fail_because: only the gate types of Table 28-2 can have a drive strength; pass_en_switchtype takes no drive_strength
:tags: 28.3.2 28.8
*/

module top;
  wire io1, io2, en;
  tranif1 (strong0, strong1) t(io1, io2, en);  // ERR
endmodule
