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

// $width with a notifier and an empty threshold (IEEE 1800-2023 31.4.4): "If the notifier is present,
// a non-null value for the threshold shall also be present."

module tc31_width_empty_threshold (input clk, input clr, input d, output q);
  reg ntfr;
  specify
    $width(negedge clr, 10, , ntfr);
  endspecify
endmodule
