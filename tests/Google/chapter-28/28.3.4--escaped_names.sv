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
:name: escaped_names
:description: gate instance names written as escaped identifiers, an escaped keyword among them
:tags: 28.3.4 5.6.1
*/

// Checks in this file:
//   CHK1: an escaped keyword as the instance name
//   CHK2: an escaped name with brackets is one instance, not an array
//   CHK3: an escaped name with a special character
//   CHK4: an escaped simple identifier is the same as the plain one

module top;
  wire o1, o2, o3, o4, a, b;
  // CHK1
  and \and (o1, a, b);
  // CHK2
  buf \b[0] (o2, a);
  // CHK3
  nmos \n+1 (o3, a, b);
  // CHK4
  not \inv (o4, a);
endmodule
