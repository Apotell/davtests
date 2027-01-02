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

// The protect pragma scope is lexical and crosses included files (IEEE 1800-2023 34.4): the
// encryption envelope opened in 34--protect-envelope-across-include.svh is closed here.

module top;
`include "34--protect-envelope-across-include.svh"
  wire h2;
`pragma protect end
endmodule
