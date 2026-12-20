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
:name: fig28_22_pull_h_medium
:description: a pull H (bufif1 with control x) on a trireg net with medium charge, as in Figure 28-22
:tags: 28.12.3 28.11
*/

module top;
  logic one = 1'b1, ctl = 1'b1;
  trireg (medium) t;
  bufif1 (pull0, pull1) amb(t, one, ctl);
  initial #1 ctl = 1'bx;
endmodule
