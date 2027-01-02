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
:name: keywords_illegal
:description: misuse of `begin_keywords and `end_keywords, and keywords used as names
:tags: 22.14 22.14.1 22.14.2
:should_fail_because: each marked line breaks a rule of 22.14
*/

`begin_keywords "1800-2005"
module m2;
  reg [63:0] logic;
endmodule
`end_keywords

`begin_keywords "1364-2005"
interface if2;
endinterface
`end_keywords

`begin_keywords "1364-1995"
module k95;
  reg always;
endmodule
`end_keywords

`begin_keywords "1800-1999"
module k_unknown;
endmodule
`end_keywords

`end_keywords

`begin_keywords "1364-2001"
module k_unclosed;
endmodule
