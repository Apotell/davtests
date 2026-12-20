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
:name: pullup_highz_err
:description: the single strength highz1 on a pullup
:should_fail_because: a pullup strength is a strength1 or a pair of strength0 and strength1, and highz1 is not a strength1 keyword
:tags: 28.3.2 28.10
*/

module top;
  wire n;
  pullup (highz1) p(n);  // ERR
endmodule
