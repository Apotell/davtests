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

// System task and function names (IEEE 1800-2023 Sec 5.6.3): "The $ character
// in a system_tf_identifier shall not be followed by white_space. A
// system_tf_identifier shall not be escaped."
// Line 24: a space after the $ is illegal.
// Line 28: an escaped name is an ordinary identifier, not a system task.

module dollar_space();
  initial $ display("x");
endmodule

module escaped_name();
  initial \$display ("x");
endmodule
