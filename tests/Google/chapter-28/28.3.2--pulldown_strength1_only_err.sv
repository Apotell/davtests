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
:name: pulldown_strength1_only_err
:description: a pulldown with only a strength1 specification
:should_fail_because: a pulldown has no strength, a strength0, or both strengths; pulldown_strength has no single strength1 form
:tags: 28.3.2 28.10
*/

module top;
  wire n;
  pulldown (weak1) p(n);  // ERR
endmodule
