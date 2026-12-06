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
:name: pkg_net_cont_assign_err
:description: a package declares a net with a net declaration assignment
:should_fail_because: packages contain no processes, so net declarations with implicit continuous assignments are not allowed
:tags: 26.2
*/

package p;
  wire w = 1'b1;
endpackage
