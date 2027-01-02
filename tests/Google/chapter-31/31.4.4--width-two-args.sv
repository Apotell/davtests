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
// $width without threshold and notifier (IEEE 1800-2023 31.4.4): "It is permissible to not specify
// both the threshold and notifier arguments, making the default value for the threshold zero."

module tc31_width_two_args (input clr, output q);
  specify
    $width(negedge clr, 10);
  endspecify
endmodule
