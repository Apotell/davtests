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
:name: instance_name_dup_err
:description: an and gate and an or gate with the same instance name g
:should_fail_because: instance names are in the module name space, so one name cannot name two gates of a module
:tags: 28.3.4 3.13
*/

module top;
  wire o1, o2, a, b;
  and g(o1, a, b);
  or g(o2, a, b);  // ERR
endmodule
