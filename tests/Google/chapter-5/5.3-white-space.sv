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

// White space characters (IEEE 1800-2023 Sec 5.3): a formfeed separates
// tokens, and a tab or a newline ends an escaped identifier (Sec 5.6.1).
// Line 23 has a formfeed between logic and the name, line 24 a tab after the
// escaped name, and line 25 ends right after the escaped name.

module top();
  logicafter_formfeed;
  logic \tab_ended	;
  logic \newline_ended
  ;
endmodule
