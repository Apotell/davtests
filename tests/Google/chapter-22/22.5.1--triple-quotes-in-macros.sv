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
:name: triple_quotes_in_macros
:description: the `""" form and triple-quoted strings in macro text
:tags: 22.5.1
*/

`define TQ(v) `"""a v`"""

module top;
  localparam string TQS = `TQ(x);
`define TEST """
two
lines""" // end of macro
  localparam string TL = `TEST;
endmodule
