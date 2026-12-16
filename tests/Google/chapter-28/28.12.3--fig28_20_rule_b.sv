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
:name: fig28_20_rule_b
:description: a strong L (bufif0 with control x) combined with an unambiguous St0, as in Figure 28-20
:tags: 28.12.3
*/

module top;
  logic zero = 1'b0, ctl = 1'bx;
  wire y;
  bufif0 (strong0, strong1) amb(y, zero, ctl);
  buf (strong0, strong1) una(y, zero);
endmodule
