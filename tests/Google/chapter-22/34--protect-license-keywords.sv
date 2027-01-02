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

// The license protect pragma keywords (IEEE 1800-2023 34.5.28, 34.5.29). Their first subkeyword,
// library, is a reserved keyword of the language; it is still a protect pragma subkeyword, as in the
// example of 34.3.1.

module top;
`pragma protect begin
`pragma protect runtime_license=(library="lic.so", feature="runSecret", entry="chk", match=42)
`pragma protect decrypt_license=(library="lic.so", entry="chk", feature="decSecret", exit="done", match=1)
  wire d;
`pragma protect end
endmodule
