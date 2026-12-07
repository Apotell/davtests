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
// IEEE 1800-2023 Sec 23.2.2.3: a later ANSI port written with a data type but no direction inherits
// IEEE 1800-2023 Sec 18.5.1: an external constraint block in the same package as its class.
package pk;
  class C;
    rand int x;
    extern constraint c;
  endclass
  constraint C::c { x > 0; }
endpackage