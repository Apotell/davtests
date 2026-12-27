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

// Triple-quoted strings (IEEE 1800-2023 Sec 5.9, new in 1800-2023): "A
// string literal is a sequence of characters enclosed by a single pair of
// double quotes (""), called a quoted string, or a triple pair of double
// quotes ("""..."""), called a triple-quoted string."
// Line 25: an unescaped double quote; lines 26-27: a newline written directly.

module top();
  initial begin
    $display("""hello "x" world""");
    $display("""first
second""");
  end
endmodule
