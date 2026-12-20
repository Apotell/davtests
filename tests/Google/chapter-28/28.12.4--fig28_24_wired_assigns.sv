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
:name: fig28_24_wired_assigns
:description: the signals of Figure 28-24, St0 and St1, on wand, triand, wor and trior nets
:tags: 28.12.4 6.6.3
*/

// Checks in this file:
//   CHK1: wired and: wand and triand
//   CHK2: wired or: wor and trior

module top;
  // CHK1
  wand wa;
  triand ta;
  assign (strong0, strong1) wa = 1'b0;
  assign (strong0, strong1) wa = 1'b1;
  assign (strong0, strong1) ta = 1'b0;
  assign (strong0, strong1) ta = 1'b1;
  // CHK2
  wor wo;
  trior to;
  assign (strong0, strong1) wo = 1'b0;
  assign (strong0, strong1) wo = 1'b1;
  assign (strong0, strong1) to = 1'b0;
  assign (strong0, strong1) to = 1'b1;
endmodule
