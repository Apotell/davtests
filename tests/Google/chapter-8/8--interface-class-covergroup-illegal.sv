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
/*
:name: interface_class_covergroup_illegal
:description: a covergroup in an interface class
:should_fail_because: a covergroup in an interface class
:tags: 8.26 8.26.9
*/

// An interface class holds only pure virtual methods, types and parameters.
// Constraint blocks and covergroups are not interface class items.
interface class cg_if;
  covergroup cg;                      // 8.26.9: covergroup in an interface class
  endgroup
endclass
