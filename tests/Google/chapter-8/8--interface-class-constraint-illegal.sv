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
:name: interface_class_constraint_illegal
:description: a constraint block in an interface class
:should_fail_because: a constraint block in an interface class
:tags: 8.26 8.26.9
*/

// An interface class holds only pure virtual methods, types and parameters.
interface class co_if;
  constraint c { 1; }                 // 8.26.9: constraint block in an interface class
endclass
