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
:name: pulldown_delay_err
:description: two delays on a pulldown
:should_fail_because: the pullup and pulldown instance declarations shall not include delay specifications
:tags: 28.3.3 28.10
*/

module top;
  wire n;
  pulldown #(1, 2) p(n);  // ERR
endmodule
